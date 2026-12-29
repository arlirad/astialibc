#include <astia/api/aio.h>

#include <limits.h>

_Static_assert(IOV_MAX == ASTIA_IOV_MAX, "IOV_MAX must mirror the kernel ABI cap");

#include "aio/pipe_signal.h"
#include "internal/aio_cq.h"
#include "internal/aio_ring_port.h"
#include "internal/file_port.h"
#include "internal/process_port.h"
#include "internal/socket_wire.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

/*
 * astia libc — the file port over the async I/O ring.
 *
 * The ABI has no synchronous read/write calls: every blocking primitive
 * is an SQE on an I/O ring.  Synchronous behavior is therefore built
 * here, one operation at a time:
 *
 *   fill SQE -> publish -> one astia_io_submit() kick -> reap the CQE by
 *   its user_data tag -> return
 *   cqe.result unchanged (negative = -errno: the port speaks the ABI's
 *   convention verbatim, file.c folds it into errno).
 *
 * The ring is set up lazily on the first file call in each thread. Signal
 * handlers use a separate thread-local ring while an interrupted operation
 * is still in flight.
 *
 * This translation unit only ever *executes* on astia (astia_raw6 is a
 * real trap there).  Host test binaries link tests/backend_host.c
 * instead; the file still compiles everywhere so the ABI never rots
 * silently — that compile is its check until a kernel-side ring exists
 * to run against.
 */

enum { RING_ENTRIES = 64, RING_CQ_ENTRIES = RING_ENTRIES * 2 };

ASTIA_STATIC_ASSERT((RING_ENTRIES & (RING_ENTRIES - 1)) == 0,
                    "ring entries must be a power of two for the CQ capacity contract");

/* Translate libc's native open word to the AIO OPENAT wire word.  Keeping
 * this table explicit prevents native values (notably O_CREAT/O_TRUNC and
 * O_DIRECTORY) from leaking into the ABI. */
static uint32_t aio_open_flags_from_native(int flags) {
    uint32_t wire = (flags & O_RDWR) == O_RDWR ? ASTIA_AIO_O_RDWR
                    : (flags & O_WRONLY)       ? ASTIA_AIO_O_WRONLY
                                               : ASTIA_AIO_O_RDONLY;

    if (flags & O_CREAT)
        wire |= ASTIA_AIO_O_CREAT;

    if (flags & O_EXCL)
        wire |= ASTIA_AIO_O_EXCL;

    if (flags & O_TRUNC)
        wire |= ASTIA_AIO_O_TRUNC;

    if (flags & O_APPEND)
        wire |= ASTIA_AIO_O_APPEND;

    if (flags & O_NONBLOCK)
        wire |= ASTIA_AIO_O_NONBLOCK;

    if (flags & O_CLOEXEC)
        wire |= ASTIA_AIO_O_CLOEXEC;

    if (flags & O_DIRECTORY)
        wire |= ASTIA_AIO_O_DIRECTORY;

    if (flags & O_NOFOLLOW)
        wire |= ASTIA_AIO_O_NOFOLLOW;

    return wire;
}

ASTIA_STATIC_ASSERT(FIO_OFF_APPEND == OFF_APPEND,
                    "port append offset must equal ABI OFF_APPEND");
ASTIA_STATIC_ASSERT(ASTIA_AIO_O_CREAT == 0x04 && ASTIA_AIO_O_TRUNC == 0x10 &&
                        ASTIA_AIO_O_APPEND == 0x20 && ASTIA_AIO_O_NONBLOCK == 0x100,
                    "AIO open flag wire values changed");
/* On 64-bit targets size_t matches the wire iovec's length, so the POSIX
 * list is handed to the ring as-is.  On 32-bit targets (MIPS O32) it is
 * converted first (transact_iovec below). */
#if UINTPTR_MAX == UINT64_MAX
ASTIA_STATIC_ASSERT(sizeof(struct iovec) == sizeof(astia_iovec) &&
                        offsetof(struct iovec, iov_base) == offsetof(astia_iovec, base) &&
                        offsetof(struct iovec, iov_len) == offsetof(astia_iovec, len),
                    "port iovec must be the ABI's astia_iovec");
#endif

static _Thread_local astia_rings* g_ring;
static _Thread_local uint64_t     g_ring_epoch;
static _Thread_local uint64_t     g_tag;
static _Thread_local astia_rings* g_signal_ring;
static _Thread_local uint64_t     g_signal_ring_epoch;
static _Thread_local uint64_t     g_signal_tag;
static _Thread_local uint64_t     g_signal_inflight;
static _Thread_local int          g_signal_transaction;
static _Thread_local uint64_t     g_inflight; /* 0: none.  Tag of an operation
                                   submitted but not yet settled: either its
                                   kick failed after publish, or it finished
                                   while the deferred table was full.  Its
                                   submission state is unknown, so it must be
                                   settled before any new SQE is written —
                                   otherwise the next enter could consume
                                   the stale entry and wait on a completion
                                   that never comes, or an append could be
                                   applied twice. */

ASTIA_STATIC_ASSERT(ASTIA_AIO_DEFERRED_CAPACITY == RING_CQ_ENTRIES,
                    "deferred table must hold every CQE the ring can produce");

static struct fio_cq_state               g_cq_state;
static _Thread_local struct fio_cq_state g_signal_cq_state;

static struct fio_cq_state* cq_state(void) {
    return g_signal_transaction ? &g_signal_cq_state : &g_cq_state;
}

/* Ring handle ownership.
 *
 * A kernel ring slot is process-owned: io_setup() records the process as its
 * owner, any thread may submit to or reap from it, and only exec/exit give it
 * back to the kernel.  The TLS handle is therefore just one reference among
 * several - the POSIX AIO slot table caches the ring a submission was made on
 * so another thread can reap its completion later.
 *
 * Every handle is tracked here with a generation ("epoch").  A carrier that
 * cached (ring, epoch) pins the handle for one use; a ring is destroyed only
 * when its last user goes away.  A carrier whose epoch no longer matches -
 * the ring was released and the address may since belong to a different ring
 * - is rejected with -EINVAL instead of dereferencing a stale mapping (the
 * #951 destroy-then-use).
 *
 * A signal handler takes the lock only when it is free: if it interrupted the
 * holder, it proceeds with an unregistered ring instead of deadlocking.  Such
 * a ring is never destroyed by libc; the kernel owns it. */
enum { FIO_RING_HANDLES_MAX = 128 };

struct fio_ring_handle {
    astia_rings* ring;
    uint64_t     epoch;
    unsigned     users;
};

static struct fio_ring_handle g_ring_handles[FIO_RING_HANDLES_MAX];
static uint64_t               g_ring_next_epoch = 1;
static volatile int           g_ring_handles_lock;

static void ring_handles_acquire(void) {
    while (__atomic_exchange_n(&g_ring_handles_lock, 1, __ATOMIC_ACQUIRE) != 0) {
        (void) ASTIA_AIO_DEFERRED_YIELD();
    }
}

static int ring_handles_try_acquire(void) {
    return __atomic_exchange_n(&g_ring_handles_lock, 1, __ATOMIC_ACQUIRE) == 0;
}

static void ring_handles_release(void) {
    __atomic_store_n(&g_ring_handles_lock, 0, __ATOMIC_RELEASE);
}

/* Per-thread nesting depth of a bracketed AIO call: a call that keeps a
 * local ring pointer on its stack.  A ring must not be destroyed while this
 * thread is inside one (#951).  The full comment lives by the guard below. */
static _Thread_local int g_ring_in_use;

/* Rings whose last handle went away while this thread was still inside a
 * bracketed call: destroying them there would unmap the ring under the
 * caller, so the destroy is deferred until the bracket ends.
 *
 * At most fio_ring_destroy_pending_capacity rings can be pending at once.
 * Overflow only happens if more rings lose their last handle inside a
 * single bracket than there are slots; the excess is not destroyed there
 * (it cannot be) and leaks until the process exits.  Each entry was already
 * unreachable through the handle table, so the leak is bounded by the ring
 * slot count.  Thread exit flushes whatever is left. */
enum { fio_ring_destroy_pending_capacity = 4 };

static _Thread_local astia_rings*
                              g_ring_destroy_pending[fio_ring_destroy_pending_capacity];
static _Thread_local unsigned g_ring_destroy_pending_count;

static void fio_destroy_ring_now(astia_rings* ring) {
    fio_cq_lock(&g_cq_state);
    fio_cq_purge(&g_cq_state, ring);
    fio_cq_unlock(&g_cq_state);

    fio_cq_lock(&g_signal_cq_state);
    fio_cq_purge(&g_signal_cq_state, ring);
    fio_cq_unlock(&g_signal_cq_state);

    (void) FIO_RING_DESTROY(ring);
}

static void fio_destroy_ring(astia_rings* ring) {
    if (ring == NULL)
        return;

    if (g_ring_in_use != 0) {
        if (g_ring_destroy_pending_count < fio_ring_destroy_pending_capacity)
            g_ring_destroy_pending[g_ring_destroy_pending_count++] = ring;

        return;
    }

    fio_destroy_ring_now(ring);
}

/* Register a TLS handle and return the epoch carriers must present. */
static long ring_handle_attach(astia_rings* ring, uint64_t* epoch) {
    struct fio_ring_handle* free_handle = NULL;

    long rc = 0;

    *epoch = 0;

    if (ring == NULL)
        return 0;

    if (__astia_signal_handler_depth != 0) {
        if (!ring_handles_try_acquire())
            return 0;
    }
    else {
        ring_handles_acquire();
    }

    for (size_t i = 0; i < FIO_RING_HANDLES_MAX; ++i) {
        struct fio_ring_handle* handle = &g_ring_handles[i];

        if (handle->ring == ring) {
            ++handle->users;

            *epoch = handle->epoch;

            goto out;
        }

        if (free_handle == NULL && handle->ring == NULL)
            free_handle = handle;
    }

    if (free_handle == NULL) {
        rc = -ENFILE;

        goto out;
    }

    free_handle->ring  = ring;
    free_handle->epoch = ++g_ring_next_epoch;
    free_handle->users = 1;
    *epoch             = free_handle->epoch;

out:
    ring_handles_release();

    return rc;
}

/* Drop one TLS handle.  Returns 1 when it was the last user, so the caller
   may destroy the ring. */
static int ring_handle_detach(astia_rings* ring, uint64_t epoch) {
    int last = 0;

    if (ring == NULL || epoch == 0)
        return 0;

    if (__astia_signal_handler_depth != 0) {
        if (!ring_handles_try_acquire())
            return 0;
    }
    else {
        ring_handles_acquire();
    }

    for (size_t i = 0; i < FIO_RING_HANDLES_MAX; ++i) {
        struct fio_ring_handle* handle = &g_ring_handles[i];

        if (handle->ring != ring || handle->epoch != epoch)
            continue;

        if (--handle->users == 0) {
            handle->ring = NULL;
            last         = 1;
        }

        break;
    }

    ring_handles_release();

    return last;
}

/* The child owns none of the rings the registry inherited from the parent:
   forget every entry without detaching, which would release the parent's
   slots out from under it. */
static void ring_handles_forget(void) {
    ring_handles_acquire();

    for (size_t i = 0; i < FIO_RING_HANDLES_MAX; ++i) {
        g_ring_handles[i] = (struct fio_ring_handle){0};
    }

    ring_handles_release();
}

/* Pin a cached (ring, epoch) for one use.  A released handle is -EINVAL:
   the caller must complete its operation without touching the ring. */
long __astia_fio_ring_pin(void* ring, uint64_t epoch) {
    long rc = -EINVAL;

    if (ring == NULL || epoch == 0)
        return -EINVAL;

    ring_handles_acquire();

    for (size_t i = 0; i < FIO_RING_HANDLES_MAX; ++i) {
        struct fio_ring_handle* handle = &g_ring_handles[i];

        if (handle->ring == (astia_rings*) ring && handle->epoch == epoch) {
            ++handle->users;

            rc = 0;

            break;
        }
    }

    ring_handles_release();

    return rc;
}

void __astia_fio_ring_unpin(void* ring, uint64_t epoch) {
    int last = 0;

    if (ring == NULL || epoch == 0)
        return;

    ring_handles_acquire();

    for (size_t i = 0; i < FIO_RING_HANDLES_MAX; ++i) {
        struct fio_ring_handle* handle = &g_ring_handles[i];

        /* Match the epoch too: after a ring is destroyed its address can be
           reused by a new ring, and a stale carrier must not drop the new
           handle's last user (#167). */
        if (handle->ring != (astia_rings*) ring || handle->epoch != epoch)
            continue;

        if (--handle->users == 0) {
            handle->ring = NULL;
            last         = 1;
        }

        break;
    }

    ring_handles_release();

    if (last)
        fio_destroy_ring((astia_rings*) ring);
}

static long ring_ensure(void) {
    if (g_ring == NULL) {
        astia_rings* r     = NULL;
        uint64_t     epoch = 0;

        long rc = FIO_RING_SETUP(RING_ENTRIES, &r);
        if (rc < 0)
            return rc;

        if (r == NULL)
            return -EIO;

        rc = ring_handle_attach(r, &epoch);
        if (rc < 0)
            return rc;

        g_ring       = r;
        g_ring_epoch = epoch;
    }

    return 0;
}

enum { FIO_WAIT_MIN_NS = 1000000 };

/* Fallback slice cap for a waiter with nothing to reap.
 *
 * The slice only bounds the cases the completion notification cannot cover
 * (a signal delivered to another thread of the process, a backend that
 * notices device readiness only while io_submit() runs).  Readiness is
 * serviced by the kernel's deferred scan on every context switch and a
 * resumed operation posts a CQE and signals, so a long slice costs no
 * wakeup latency; leaving it at a few milliseconds made every idle AIO
 * waiter re-kick io_submit() and re-arm sigtimedwait() ~250 times a second,
 * which pegged the CPU on the slow ppc32 lane (astiakrn#1084). */
enum { FIO_WAIT_MAX_SHIFT = 7 };

#ifdef ASTIA_FIO_RING_TEST
static unsigned g_test_waits;
#endif

/* CQ notification.
 *
 * The kernel bumps cq->notify_generation and raises SIGAIO when it posts a
 * completion while the current generation is unacknowledged.  SIGAIO's
 * default disposition is ignore, so without a handler a parked waiter would
 * only wake on its backoff timeout.  The handler below turns the signal into
 * a futex wake on one process-wide word; every waiter samples that word
 * after arming the notification, so a completion posted while it sleeps
 * wakes it immediately instead of after the 1/2/4 ms backoff. */
/* Wakeup generation for parked AIO waiters.
 *
 * Written from the SIGAIO handler, so every access must be async-signal-safe.
 * On SPARC a 4-byte atomic op is a libcall that spins on one process-wide
 * ldstub lock; a SIGAIO delivered while the interrupted code holds that lock
 * would spin forever in the handler on its own CPU.  The word only has to
 * *change* for the futex compare to fail, so plain volatile accesses with
 * compiler barriers are enough here: a lost update can at worst delay a
 * wakeup to the waiter's backoff timeout, never lose one. */
static volatile uint32_t g_aio_notify_word;

static void fio_aio_notify(void) {
    __asm__ volatile("" ::: "memory");

    g_aio_notify_word = g_aio_notify_word + 1;

    __asm__ volatile("" ::: "memory");

#ifdef ASTIA_FIO_RING_TEST
    /* The host fixture has no futex to wake; it observes the word instead. */
#else
    (void) astia_futex((uint64_t*) (uintptr_t) &g_aio_notify_word, FUTEX_WAKE_PRIVATE,
                       INT_MAX, NULL, 0, NULL);
#endif
}

#ifndef ASTIA_FIO_RING_TEST

enum {
    FIO_NOTIFY_UNKNOWN = 0,
    FIO_NOTIFY_INSTALLING,
    FIO_NOTIFY_OURS,
    FIO_NOTIFY_FOREIGN,
};

static int g_aio_notify_owner;

static void fio_aio_notify_handler(int signal_number) {
    (void) signal_number;

    const int saved = errno;

    fio_aio_notify();

    errno = saved;
}

/* Install the completion handler once per process, and only when the
 * application has not claimed SIGAIO itself: an application handler is
 * never replaced.  A foreign owner keeps the bounded backoff as the only
 * wakeup, which is still correct, just not immediate. */
static void fio_aio_notify_install(void) {
    int expected = FIO_NOTIFY_UNKNOWN;

    if (!__atomic_compare_exchange_n(&g_aio_notify_owner, &expected,
                                     FIO_NOTIFY_INSTALLING, 0, __ATOMIC_ACQ_REL,
                                     __ATOMIC_ACQUIRE))
        return;

    struct sigaction current;

    if (sigaction(SIGAIO, NULL, &current) != 0) {
        __atomic_store_n(&g_aio_notify_owner, FIO_NOTIFY_FOREIGN, __ATOMIC_RELEASE);

        return;
    }

    /* A forked child inherits both the handler and the owner word.  The
       owner word may have been re-resolved since (or lost an in-flight
       install to fork), so recognise our own inherited handler instead of
       classifying it as foreign. */
    if (current.sa_handler == fio_aio_notify_handler) {
        __atomic_store_n(&g_aio_notify_owner, FIO_NOTIFY_OURS, __ATOMIC_RELEASE);

        return;
    }

    if (current.sa_handler != SIG_DFL && current.sa_handler != SIG_IGN) {
        __atomic_store_n(&g_aio_notify_owner, FIO_NOTIFY_FOREIGN, __ATOMIC_RELEASE);

        return;
    }

    struct sigaction action;

    memset(&action, 0, sizeof action);

    action.sa_handler = fio_aio_notify_handler;
    action.sa_flags   = SA_RESTART;

    const int rc = sigaction(SIGAIO, &action, NULL);

    __atomic_store_n(&g_aio_notify_owner, rc == 0 ? FIO_NOTIFY_OURS : FIO_NOTIFY_FOREIGN,
                     __ATOMIC_RELEASE);
}

#endif

/* Park between ring kicks.
 *
 * The ring is asynchronous: once the SQEs are kicked there is nothing to do
 * in userspace until a CQE appears, and several backends only look for
 * readiness while io_submit() runs.  Spinning on io_submit() + yield keeps
 * every waiter runnable and burns a full CPU each (the SSH stall).  Park on
 * the CQ notification instead: arm it, then sleep on the futex word the
 * SIGAIO handler bumps.  A completion wakes the waiter immediately; the
 * timeout is only the backstop for a process that blocks SIGAIO or owns the
 * signal with its own handler, and it backs off while nothing completes.
 * Progress (a reaped completion) resets the backoff. */

/* Per-thread nesting depth of AIO calls that cache a ring pointer.
 *
 * The wait, the synchronous transaction, the batch and poll all keep a local
 * ring pointer on their stack across points where a release could run.  A
 * release must not detach the last handle under such a call (#951, #167), so
 * fio_release_rings() skips while this depth is non-zero.  The depth is
 * bracketed by fio_ring_use_enter() and a cleanup guard: every return path,
 * including the early ones, has to drop it again or this thread would never
 * release its ring. */

/* RAII bracket for the in-use depth.  The bracketed functions return early
 * from several places, so the decrement lives in a cleanup handler instead
 * of at the bottom. */
typedef struct {
    int* depth;
} fio_ring_use_guard;

static void fio_ring_use_leave(fio_ring_use_guard* guard) {
    --*guard->depth;

    /* The bracket that kept a ring alive just ended: run any destroy that
       was deferred while it was open. */
    if (*guard->depth == 0 && g_ring_destroy_pending_count != 0) {
        const unsigned count = g_ring_destroy_pending_count;

        g_ring_destroy_pending_count = 0;

        for (unsigned i = 0; i < count; ++i) {
            fio_destroy_ring_now(g_ring_destroy_pending[i]);
        }
    }
}

static fio_ring_use_guard fio_ring_use_enter(void) {
    fio_ring_use_guard guard;

    guard.depth = &g_ring_in_use;

    ++g_ring_in_use;

    return guard;
}

static void fio_ring_wait(unsigned* idle, astia_rings* ring) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    const unsigned shift = *idle < FIO_WAIT_MAX_SHIFT ? *idle : FIO_WAIT_MAX_SHIFT;

    if (*idle < FIO_WAIT_MAX_SHIFT)
        ++*idle;

#ifndef ASTIA_FIO_RING_TEST
    fio_aio_notify_install();
#endif

    /* Arm the notification: acknowledging the generation already drained
       lets the kernel signal the next completion.  Sample the futex word
       before the CQ re-check, so a completion racing this park either shows
       up in the CQ (no park) or changes the word (the futex compare fails
       and the wait returns immediately) - the wakeup cannot be lost. */
    astia_cq_ring* cq = astia_rings_cq(ring);

    __atomic_store_n(&cq->notify_ack,
                     __atomic_load_n(&cq->notify_generation, __ATOMIC_ACQUIRE),
                     __ATOMIC_RELEASE);

    __asm__ volatile("" ::: "memory");

    const uint32_t expected = g_aio_notify_word;

    __asm__ volatile("" ::: "memory");

    if (astia_cq_ready(ring) != 0)
        return;

#ifdef ASTIA_FIO_RING_TEST
    (void) shift;

    ++g_test_waits;
    (void) fio_test_ring_park(&g_aio_notify_word, expected);
#else
    /* SIGAIO is the only wakeup the kernel can deliver to a blocked AIO
       waiter: the completion path wakes signal waits, but it does not
       interrupt an arbitrary futex wait, so a futex park would depend on
       its timeout alone - and a timeout that never expires (the kernel
       can stop running ticks) leaves the waiter asleep with its CQE
       already posted.  When we own SIGAIO, wait for it with
       sigtimedwait: block it for the duration so this wait owns the
       signal, and replay the handler's work (word bump + futex wake) when
       it fires, so waiters sharing the word wake too.  A foreign SIGAIO
       owner keeps the futex park, which is still correct, just not
       immediate. */
    if (__atomic_load_n(&g_aio_notify_owner, __ATOMIC_ACQUIRE) == FIO_NOTIFY_OURS) {
        astia_timespec timeout;

        sigset_t set;
        sigset_t saved;

        timeout.tv_sec  = 0;
        timeout.tv_nsec = (int64_t) (FIO_WAIT_MIN_NS << shift);

        sigemptyset(&set);
        sigaddset(&set, SIGAIO);

        if (sigprocmask(SIG_BLOCK, &set, &saved) == 0) {
            const long waited =
                astia_sigtimedwait((const astia_sigset_t*) &set, NULL, &timeout);

            (void) sigprocmask(SIG_SETMASK, &saved, NULL);

            if (waited == SIGAIO)
                fio_aio_notify();

            return;
        }
    }

    astia_timespec deadline;

    if (astia_clock_gettime(CLOCK_MONOTONIC, &deadline) < 0) {
        (void) FIO_RING_YIELD();

        return;
    }

    deadline.tv_nsec += (int64_t) (FIO_WAIT_MIN_NS << shift);

    while (deadline.tv_nsec >= 1000000000) {
        deadline.tv_nsec -= 1000000000;

        ++deadline.tv_sec;
    }

    (void) astia_futex((uint64_t*) (uintptr_t) &g_aio_notify_word, FUTEX_WAIT_PRIVATE,
                       expected, &deadline, 0, NULL);
#endif
}

/* The kernel parking slice for a CQ wait.
 *
 * The kernel raises SIGAIO when it posts a completion and the handler wakes
 * the futex word, so a published completion is immediate.  The slice only
 * bounds the fallback cases: a backend that notices device readiness only
 * while io_submit() runs, and a completion another thread reaped before this
 * waiter could look at it.  100 ms keeps the idle cost near zero while
 * staying far below the SSH latency this wait exists to remove. */
/* Park slice: the fallback deadline for one park.  A lost wakeup costs at
   most this long, so keep it short enough to be a latency bound rather than
   a hang, while still far longer than a scheduler round trip (the point of
   parking is to sleep, not to spin).  1 ms keeps MIPS's intermittent
   behaviour and leaves ppc32 asleep between completions. */
enum { FIO_PARK_SLICE_NS = 1000000 };

static uint64_t fio_now_ns(void) {
    astia_timespec now;

    if (astia_clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return 0;

    if (now.tv_sec < 0 || now.tv_nsec < 0)
        return 0;

    return (uint64_t) now.tv_sec * 1000000000ull + (uint64_t) now.tv_nsec;
}

/* Park until a completion notification, the slice, or `deadline` (absolute
 * CLOCK_MONOTONIC ns; UINT64_MAX means no caller deadline).
 *
 * The caller has just checked the CQ and found nothing for its tag.  Arm the
 * notification first (acknowledge the generation already delivered), then
 * sample the notify word and re-check the CQ, then compare-and-wait on the
 * sampled word:
 *
 *   - a completion published before the sample is in the CQ, so the re-check
 *     returns instead of parking;
 *   - one published after the sample bumps the word from the SIGAIO handler,
 *     so either the re-check sees it or FUTEX_WAIT's value compare fails and
 *     returns immediately - the wakeup can never be lost between the two.
 *
 * The waited-on word must be g_aio_notify_word, the one fio_aio_notify()
 * wakes: the kernel bumps cq->notify_generation and raises SIGAIO, it never
 * futex-wakes that generation itself.
 */
#ifdef ASTIA_FIO_RING_TEST
/* Host seam for the park.  The default keeps the old yield behaviour; a
 * fixture that models the CQ notification overrides it to deliver withheld
 * completions and bump the notify word. */
long __attribute__((weak)) fio_test_ring_park_notify(volatile uint32_t* word,
                                                     uint32_t           expected) {
    (void) word;
    (void) expected;

    return FIO_RING_YIELD();
}
#endif

static void fio_ring_park(astia_rings* ring, uint64_t deadline) {
    astia_cq_ring* cq = astia_rings_cq(ring);

    uint32_t expected;

#ifndef ASTIA_FIO_RING_TEST
    astia_timespec timeout;

    uint64_t now;
    uint64_t when;

    /* The waiter sleeps on the word the SIGAIO handler wakes, so the handler
       must exist before the word is sampled. */
    fio_aio_notify_install();
#endif

    /* Arm the CQ notification: acknowledging the generation already drained
       lets the kernel signal the next completion. */
    __atomic_store_n(&cq->notify_ack,
                     __atomic_load_n(&cq->notify_generation, __ATOMIC_ACQUIRE),
                     __ATOMIC_RELEASE);

    /* Sample the futex word *before* the CQ re-check.  A completion that
       lands after the sample bumps the word (the SIGAIO handler), so the
       futex compare fails and the wait returns instead of sleeping; one
       that landed before the sample is already visible in the CQ. */
    __asm__ volatile("" ::: "memory");

    expected = g_aio_notify_word;

    __asm__ volatile("" ::: "memory");

    if (astia_cq_ready(ring) != 0)
        return;

#ifdef ASTIA_FIO_RING_TEST
    (void) deadline;

    (void) fio_test_ring_park_notify(&g_aio_notify_word, expected);
#else
    now = fio_now_ns();
    if (now == 0) {
        (void) FIO_RING_YIELD();

        return;
    }

    when = now + FIO_PARK_SLICE_NS;

    if (deadline < when)
        when = deadline;

    timeout.tv_sec  = (int64_t) (when / 1000000000ull);
    timeout.tv_nsec = (int64_t) (when % 1000000000ull);

    /* Wait on the word fio_aio_notify() wakes.  Waiting on the CQ generation
       itself parks with nothing able to wake it: the kernel bumps that word
       but only signals SIGAIO, and the handler wakes g_aio_notify_word. */
    (void) astia_futex((uint64_t*) (uintptr_t) &g_aio_notify_word, FUTEX_WAIT_PRIVATE,
                       expected, &timeout, 0, NULL);
#endif
}

/* Blocking completion wait for a ring handle cached by the POSIX AIO layer.
 * The handle is pinned for the wait: another carrier may release its last
 * reference at any time and the epoch check rejects a recycled address. */
long __astia_fio_aio_wait(void* ring, uint64_t epoch, uint64_t deadline_ns) {
    if (ring == NULL)
        return -EINVAL;

    if (__astia_fio_ring_pin(ring, epoch) < 0)
        return -EINVAL;

    fio_ring_park((astia_rings*) ring, deadline_ns);

    __astia_fio_ring_unpin(ring, epoch);

    return 0;
}

/* #1248: clang's mips64 abicalls codegen treats the raw `syscall` asm as
 * touching only $v0, so it keeps live values in caller-saved registers across
 * the trap and reuses them afterwards, and the $gp fixup it emits after the
 * trap leaks into the caller.  The kernel is free to clobber those registers
 * (observed: $t2 comes back zeroed while the cq state spill slot is still
 * valid).  Keep the submit inside a real call boundary: the compiler then has
 * to keep the cq state pointer in a callee-saved register or its stack slot
 * and re-materialize it after the call, and the callee restores $gp before
 * returning. */
static __attribute__((noinline)) long fio_submit(astia_rings* ring, uint32_t entries) {
    return FIO_RING_SUBMIT(ring, entries);
}

/* Settle an operation with an unknown fate: reap its completion, kicking
 * with to_submit=1 when the queue looks empty — resubmission is
 * idempotent (an entry the kernel already consumed is not consumed
 * again).  Returns 0 once settled; the *result* is discarded, because
 * the call that lost the race has already reported its failure to its
 * caller.  Returns < 0 only when the ring cannot be waited on at all —
 * then g_inflight stays set and the next transaction stops at this same
 * gate instead of compounding the unknown state. */
static long settle(void) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    struct fio_cq_state* state = cq_state();

    long result;

    for (;;) {
        astia_cqe* c;

        long rc;

        fio_cq_lock(state);

        if (fio_deferred_take(state, g_ring, g_ring_epoch, g_inflight, &result)) {
            g_inflight = 0;

            fio_cq_unlock(state);

            return 0;
        }

        c = astia_cq_peek(g_ring);
        if (c != NULL) {
            int ours = (c->user_data == g_inflight);

            if (!ours &&
                !fio_deferred_put(state, g_ring, g_ring_epoch, c->user_data, c->result)) {
                fio_cq_unlock(state);

                return -EAGAIN;
            }

            astia_cq_consume(g_ring, 1);

            if (ours) {
                g_inflight = 0;

                fio_cq_unlock(state);

                return 0;
            }

            fio_cq_unlock(state);

            continue; /* not the tag we owe — keep reaping */
        }

        fio_cq_unlock(state);

        rc = fio_submit(g_ring, 1);
        if (rc < 0)
            return rc;

        (void) FIO_RING_YIELD();
    }
}

/* One operation, start to finish: the sync story of the async ring.
 * Exactly one SQE is in flight at a time, so the first completion we
 * find with our tag is ours and nothing else can be pending. */
static long transact(uint32_t op, int32_t fd, uint64_t off, const void* addr,
                     uint32_t len, uint32_t op_flags, uint32_t aux) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    struct fio_cq_state* state;
    astia_rings*         r;
    astia_sqe*           s;
    astia_cqe*           c;
    uint64_t             tag;

    long rc;

    if (__astia_signal_handler_depth != 0 && !g_signal_transaction) {
        astia_rings* saved_ring     = g_ring;
        uint64_t     saved_epoch    = g_ring_epoch;
        uint64_t     saved_tag      = g_tag;
        uint64_t     saved_inflight = g_inflight;

        g_signal_transaction = 1;
        g_ring               = g_signal_ring;
        g_ring_epoch         = g_signal_ring_epoch;
        g_tag                = g_signal_tag;
        g_inflight           = g_signal_inflight;
        rc                   = transact(op, fd, off, addr, len, op_flags, aux);
        g_signal_ring        = g_ring;
        g_signal_ring_epoch  = g_ring_epoch;
        g_signal_tag         = g_tag;
        g_signal_inflight    = g_inflight;
        g_ring               = saved_ring;
        g_ring_epoch         = saved_epoch;
        g_tag                = saved_tag;
        g_inflight           = saved_inflight;
        g_signal_transaction = 0;

        return rc;
    }

    rc = ring_ensure();
    if (rc < 0)
        return rc;

    if (g_inflight != 0) { /* an earlier kick failed: settle it first */
        rc = settle();
        if (rc < 0)
            return rc;
    }

    state = cq_state();

    fio_cq_lock(state);

    const int deferred_full = state->count >= RING_CQ_ENTRIES;

    fio_cq_unlock(state);

    if (deferred_full)
        return -EAGAIN;

    r   = g_ring;
    tag = ++g_tag;

    s = astia_sqe_slot(r);
    if (s == NULL) {
        /* Full SQ means the kernel has not drained earlier entries —
           kick it and retry once.  Unreachable while operations are 1:1. */
        (void) fio_submit(r, 1);

        s = astia_sqe_slot(r);
        if (s == NULL)
            return -EBUSY;
    }

    memset(s, 0, sizeof *s);

    s->op        = op;
    s->fd        = fd;
    s->op_flags  = op_flags;
    s->offset    = off;
    s->address   = (uint64_t) (uintptr_t) addr;
    s->length    = len;
    s->aux       = aux;
    s->user_data = tag;

    astia_sq_publish(r, 1);

    rc = fio_submit(r, 1);
    if (rc < 0) {
        /* The kick failed after publish: the SQE may or may not be in
           flight.  One retry — resubmitting an already-consumed entry
           is a no-op — and if that fails too, record the tag and stop:
           the next transaction settles it before touching the queue,
           so no operation is ever applied twice and no waiter can hang
           on a completion that will never come. */
        rc = FIO_RING_SUBMIT(r, 1);
        if (rc < 0) {
            g_inflight = tag;

            return rc;
        }
    }

    for (;;) {
        fio_cq_lock(state);

        if (fio_deferred_take(state, r, g_ring_epoch, tag, &rc)) {
            fio_cq_unlock(state);

            return rc;
        }

        c = astia_cq_peek(r);
        if (c == NULL) {
            fio_cq_unlock(state);

            rc = FIO_RING_SUBMIT(r, 0);
            if (rc < 0)
                return rc;

            fio_ring_park(r, UINT64_MAX);
            continue;
        }

        if (c->user_data == tag) {
            rc = c->result;

            astia_cq_consume(r, 1);

            fio_cq_unlock(state);

            return rc;
        }

        if (!fio_deferred_put(state, r, g_ring_epoch, c->user_data, c->result)) {
            g_inflight = tag;

            fio_cq_unlock(state);

            return -EAGAIN;
        }

        astia_cq_consume(r, 1);

        fio_cq_unlock(state);
    }
}

static long aio_submit_op(uint32_t op, int fd, uint32_t op_flags, uint64_t off,
                          const void* address, uint32_t length, uint64_t* tag_out) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    astia_rings* r;
    astia_sqe*   s;
    uint64_t     tag;

    long rc;

    if (tag_out == NULL)
        return -EINVAL;

    rc = ring_ensure();
    if (rc < 0)
        return rc;

    if (g_inflight != 0) {
        rc = settle();
        if (rc < 0)
            return rc;
    }

    r = g_ring;
    s = astia_sqe_slot(r);
    if (s == NULL) {
        rc = FIO_RING_SUBMIT(r, 0);
        if (rc < 0)
            return rc;

        s = astia_sqe_slot(r);
        if (s == NULL)
            return -EBUSY;
    }

    tag = ++g_tag;

    memset(s, 0, sizeof *s);

    s->op        = op;
    s->fd        = fd;
    s->op_flags  = op_flags;
    s->offset    = off;
    s->address   = (uint64_t) (uintptr_t) address;
    s->length    = length;
    s->user_data = tag;

    astia_sq_publish(r, 1);

    rc = FIO_RING_SUBMIT(r, 1);
    if (rc < 0) {
        rc = FIO_RING_SUBMIT(r, 1);
        if (rc < 0) {
            g_inflight = tag;

            return rc;
        }
    }

    if (rc != 1)
        return -EBUSY;

    *tag_out = tag;

    return 0;
}

long __astia_fio_aio_submit(int fd, uint64_t off, void* buf, size_t n, int write,
                            uint64_t* tag_out) {
    if (n > UINT32_MAX)
        return -EINVAL;

    return aio_submit_op(write ? OP_WRITE : OP_READ, fd, ASTIA_AIO_POSITIONED, off, buf,
                         (uint32_t) n, tag_out);
}

long __astia_fio_aio_fsync(int fd, uint64_t* tag_out) {
    return aio_submit_op(OP_FSYNC, fd, 0, 0, NULL, 0, tag_out);
}

long __astia_fio_aio_context(void** ring) {
    if (ring == NULL)
        return -EINVAL;

    *ring = g_ring;

    return 0;
}

uint64_t __astia_fio_aio_epoch(void) {
    return g_ring_epoch;
}

long __astia_fio_aio_result(void* ring, uint64_t epoch, uint64_t tag, long* result) {
    struct fio_cq_state* state = &g_cq_state;
    astia_rings*         r     = ring != NULL ? ring : g_ring;
    astia_cqe*           c;

    long rc;

    if (result == NULL)
        return -EINVAL;

    if (r == NULL)
        return 0;

    for (;;) {
        fio_cq_lock(state);

        if (fio_deferred_take(state, r, epoch, tag, result)) {
            fio_cq_unlock(state);

            return 1;
        }

        c = astia_cq_peek(r);
        if (c == NULL) {
            fio_cq_unlock(state);

            break;
        }

        if (c->user_data == tag) {
            *result = c->result;

            astia_cq_consume(r, 1);

            fio_cq_unlock(state);

            return 1;
        }

        if (!fio_deferred_put(state, r, epoch, c->user_data, c->result)) {
            fio_cq_unlock(state);

            return -EAGAIN;
        }

        astia_cq_consume(r, 1);

        fio_cq_unlock(state);
    }

    rc = FIO_RING_SUBMIT(r, 0);

    return rc < 0 ? rc : 0;
}

/* Release one lazily acquired ring handle, and destroy the ring only when
   this was its last user.

   A ring slot is process-owned, not thread-owned: the POSIX AIO slot table
   keeps the ring a submission was made on, and any thread may reap through
   it later.  Destroying the mapping under such a user is exactly the
   destroy-then-use fault: the next cq_off read takes a TLB load on the
   unmapped header.  The kernel already releases every process-owned slot in
   io_exec_process()/io_exit_process(), so a handle that still has users is
   left to that teardown instead.  Returns 1 when the ring was destroyed. */
static int fio_release_ring(astia_rings** ring, uint64_t* epoch) {
    astia_rings* r = *ring;
    uint64_t     e = *epoch;

    if (r == NULL)
        return 0;

    /* Forget the handle before the destroy: a signal arriving between the
       two must acquire a fresh ring, never re-enter this one. */
    *ring  = NULL;
    *epoch = 0;

    __astia_aio_forget_ring(r);

    if (!ring_handle_detach(r, e))
        return 0;

    fio_destroy_ring(r);

    return 1;
}

/* Release this thread's ring handles.  The normal ring and the separate
   signal-handler transaction ring may alias; detaching both handles balances
   the two attach calls and destroys the slot once. */
static void fio_release_rings(void) {
    /* A bracketed AIO call still has the ring on its stack: detaching the
       last handle here would unmap it under the call.  On a successful exec
       the kernel releases the slot anyway; on a failed one the ring must
       stay usable. */
    if (g_ring_in_use != 0)
        return;

    const int normal = fio_release_ring(&g_ring, &g_ring_epoch);
    const int signal = fio_release_ring(&g_signal_ring, &g_signal_ring_epoch);

    if (normal) {
        g_inflight = 0;
        g_tag      = 0;
    }

    if (signal) {
        g_signal_tag         = 0;
        g_signal_inflight    = 0;
        g_signal_transaction = 0;

        fio_cq_reset(&g_signal_cq_state);
    }
}

void __astia_fio_prepare_exec(void) {
    /* Exec replaces the image and the process keeps its identity.  Release
       the handles nothing else holds; a ring still pinned by a cached AIO
       slot stays mapped because exec may fail, and on success the kernel's
       io_exec_process() releases every slot anyway.  The shared deferred
       table is purged per released ring, never reset wholesale - other
       threads' completions may still live in it. */
    fio_release_rings();
}

/* Release this thread's ring when it exits: a kernel ring slot is process
   owned, but the TLS handle is one reference per thread, and nothing else
   drops it - a thread that used aio would otherwise leak a handle and its
   mapping until the 128-handle table is exhausted.  The slot itself survives
   while other threads (or cached AIO slots) still hold references. */
void __astia_fio_thread_exit(void) {
    if (g_ring_in_use == 0)
        fio_release_rings();

    /* A thread can exit from inside a bracketed call (pthread_exit from a
       handler or a cleanup): the deferred destroys would otherwise die with
       the TLS block.  After this point the thread never touches the rings
       again, so run them even when the depth is non-zero. */
    if (g_ring_destroy_pending_count != 0) {
        const unsigned count = g_ring_destroy_pending_count;

        g_ring_destroy_pending_count = 0;

        for (unsigned i = 0; i < count; ++i) {
            fio_destroy_ring_now(g_ring_destroy_pending[i]);
        }
    }
}

void __astia_fio_prepare_fork(void) {
    /* Never release the ring under an in-progress AIO call in this thread:
       the call holds a local ring pointer (#951, #167). */
    if (g_ring_in_use != 0)
        return;

    /* Fork keeps the ring with the parent: nothing is destroyed here.  The
       child drops the inherited handles in __astia_fio_after_fork(), and
       the parent's slots stay owned by the parent until its exec or exit.
       Releasing in the parent would unmap the very ring its other threads
       still reference. */
}

long __astia_fio_open(const char* path, int flags, int mode) {
    uint32_t of;

    if ((flags & FIO_READ) && (flags & FIO_WRITE))
        of = ASTIA_AIO_O_RDWR;
    else if (flags & FIO_WRITE)
        of = ASTIA_AIO_O_WRONLY;
    else
        of = ASTIA_AIO_O_RDONLY;

    if (flags & FIO_CREAT)
        of |= ASTIA_AIO_O_CREAT;

    if (flags & FIO_EXCL)
        of |= ASTIA_AIO_O_EXCL;

    if (flags & FIO_TRUNC)
        of |= ASTIA_AIO_O_TRUNC;

    if (flags & FIO_APPEND)
        of |= ASTIA_AIO_O_APPEND;

    if (flags & FIO_NONBLOCK)
        of |= ASTIA_AIO_O_NONBLOCK;

    if (flags & FIO_CLOEXEC)
        of |= ASTIA_AIO_O_CLOEXEC;

    if (flags & FIO_DIRECTORY)
        of |= ASTIA_AIO_O_DIRECTORY;

    if (flags & FIO_NOFOLLOW)
        of |= ASTIA_AIO_O_NOFOLLOW;

    return transact(OP_OPENAT, AT_FDCWD, 0, path, 0, of, (uint32_t) mode);
}

long __astia_fio_openat(int dirfd, const char* path, int flags, int mode) {
    uint32_t of = aio_open_flags_from_native(flags);

    return transact(OP_OPENAT, dirfd, 0, path, 0, of, (uint32_t) mode);
}

long __astia_fio_read(int fd, uint64_t off, void* buf, size_t n) {
    if (n > UINT32_MAX)
        return -EINVAL;

    return transact(OP_READ, fd, off, buf, (uint32_t) n, 0, 0);
}

static void batch_unpublish(astia_rings* r, size_t entries) {
    astia_sq_ring* sq   = astia_rings_sq(r);
    uint32_t       tail = __atomic_load_n(&sq->tail, __ATOMIC_RELAXED);

    __atomic_store_n(&sq->tail, tail - (uint32_t) entries, __ATOMIC_RELEASE);
}

long __astia_fio_read_batch(struct astia_fio_batch_read* requests, size_t count) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    struct fio_cq_state* state;
    astia_rings*         r;
    astia_sq_ring*       sq;

    unsigned char outstanding[RING_ENTRIES];

    uint64_t first;
    uint32_t head;
    uint32_t tail;
    uint32_t queued;
    uint32_t free_slots;

    size_t submitted;
    size_t accepted;
    size_t completed = 0;

    long rc;

    if (count == 0)
        return 0;

    if (count > RING_ENTRIES)
        return -EINVAL;

    if (requests == NULL)
        return -EFAULT;

    for (size_t i = 0; i < count; ++i) {
        if (requests[i].length > UINT32_MAX)
            return -EINVAL;

        requests[i].result = -EAGAIN;
    }

    rc = ring_ensure();
    if (rc < 0)
        return rc;

    if (g_inflight != 0) {
        rc = settle();
        if (rc < 0)
            return rc;
    }

    state = cq_state();
    r     = g_ring;
    sq    = astia_rings_sq(r);

    tail = __atomic_load_n(&sq->tail, __ATOMIC_RELAXED);
    head = __atomic_load_n(&sq->head, __ATOMIC_ACQUIRE);

    if (tail - head > sq->entries)
        return -EINVAL;

    queued     = tail - head;
    free_slots = sq->entries - queued;

    if (free_slots == 0)
        return -EAGAIN;

    submitted = count < free_slots ? count : free_slots;
    first     = g_tag + 1;

    for (size_t i = 0; i < submitted; ++i) {
        astia_sqe* s = astia_sqe_slot(r);
        if (s == NULL) {
            submitted = i;

            break;
        }

        memset(s, 0, sizeof *s);

        s->op        = OP_READ;
        s->fd        = requests[i].fd;
        s->offset    = requests[i].offset;
        s->address   = (uint64_t) (uintptr_t) requests[i].buffer;
        s->length    = (uint32_t) requests[i].length;
        s->user_data = ++g_tag;

        astia_sq_publish(r, 1);
    }

    if (submitted == 0)
        return -EAGAIN;

    rc = FIO_RING_SUBMIT(r, queued + (uint32_t) submitted);
    if (rc < 0) {
        batch_unpublish(r, submitted);

        return rc;
    }

    if ((uint32_t) rc <= queued) {
        batch_unpublish(r, submitted);

        return -EAGAIN;
    }

    accepted = (size_t) rc - queued;
    if (accepted > submitted)
        accepted = submitted;

    if (accepted < submitted)
        batch_unpublish(r, submitted - accepted);

    memset(outstanding, 1, accepted);

    while (completed < accepted) {
        astia_cqe* c;
        uint64_t   tag;

        long   result;
        size_t index = 0;
        int    ours  = 0;

        fio_cq_lock(state);

        for (size_t i = 0; i < accepted; ++i) {
            if (!outstanding[i] ||
                !fio_deferred_take(state, r, g_ring_epoch, first + i, &result))
                continue;

            requests[i].result = result;
            outstanding[i]     = 0;

            ++completed;
        }

        if (completed == accepted) {
            fio_cq_unlock(state);

            break;
        }

        c = astia_cq_peek(r);
        if (c == NULL) {
            fio_cq_unlock(state);

            rc = FIO_RING_SUBMIT(r, 0);
            if (rc < 0)
                return rc;

            fio_ring_park(r, UINT64_MAX);

            continue;
        }

        tag = c->user_data;

        if (tag >= first && tag - first < accepted) {
            index = (size_t) (tag - first);
            ours  = outstanding[index];
        }

        if (ours) {
            requests[index].result = c->result;
            outstanding[index]     = 0;

            ++completed;
        }
        else if (!fio_deferred_put(state, r, g_ring_epoch, tag, c->result)) {
            fio_cq_unlock(state);

            return -EAGAIN;
        }

        astia_cq_consume(r, 1);
        fio_cq_unlock(state);
    }

    return (long) accepted;
}

long __astia_fio_write(int fd, uint64_t off, const void* buf, size_t n) {
    if (n > UINT32_MAX)
        return -EINVAL;

    return __astia_aio_pipe_signal(transact(OP_WRITE, fd, off, buf, (uint32_t) n, 0, 0),
                                   0);
}

long __astia_fio_ftruncate(int fd, uint64_t length) {
    return transact(OP_FTRUNCATE, fd, length, NULL, 0, 0, 0);
}

long __astia_fio_fallocate(int fd, uint64_t offset, uint64_t length, uint32_t mode) {
    return transact(OP_FALLOCATE, fd, offset, (const void*) (uintptr_t) length, 0, 0,
                    mode);
}

long __astia_fio_fsync(int fd) {
    return transact(OP_FSYNC, fd, 0, NULL, 0, 0, 0);
}

#if UINTPTR_MAX != UINT64_MAX
/* The wire iovec keeps a 64-bit length while size_t is 32-bit here, so a
 * POSIX list cannot be passed through: convert it, spilling to the heap
 * only for unusually long lists.  For READV/WRITEV the SQE's length is the
 * entry *count* and its address the list itself. */
#define FIO_IOVEC_STACK 32
static long transact_iovec(uint32_t op, int fd, uint64_t off, const struct iovec* iov,
                           uint32_t count) {
    astia_iovec  stack[FIO_IOVEC_STACK];
    astia_iovec* wire = stack;

    if (count == 0)
        return 0;

    if (count > FIO_IOVEC_STACK) {
        wire = malloc(count * sizeof *wire);
        if (wire == NULL)
            return -ENOMEM;
    }

    for (uint32_t index = 0; index < count; ++index) {
        wire[index].base = iov[index].iov_base;
        wire[index].len  = iov[index].iov_len;
    }

    long rc = transact(op, fd, off, wire, count, 0, 0);

    if (wire != stack)
        free(wire);

    return rc;
}
#endif

long __astia_fio_readv(int fd, uint64_t off, const struct iovec* iov, uint32_t count) {
#if UINTPTR_MAX == UINT64_MAX
    /* The layout assert above is what makes this cast sound. */
    return transact(OP_READV, fd, off, iov, count, 0, 0);
#else
    return transact_iovec(OP_READV, fd, off, iov, count);
#endif
}

long __astia_fio_writev(int fd, uint64_t off, const struct iovec* iov, uint32_t count) {
#if UINTPTR_MAX == UINT64_MAX
    return __astia_aio_pipe_signal(transact(OP_WRITEV, fd, off, iov, count, 0, 0), 0);
#else
    return __astia_aio_pipe_signal(transact_iovec(OP_WRITEV, fd, off, iov, count), 0);
#endif
}

long __astia_fio_close(int fd) {
    return transact(OP_CLOSE, fd, 0, NULL, 0, 0, 0);
}

long __astia_fio_size(int fd, uint64_t* out) {
    astia_stat st;

    long rc;

    /* fstat convention pinned by the STATX row's footnote in
       <astia/api/aio.h>: address NULL -> fd is the stat target,
       offset the stat* out-parameter. */
    memset(&st, 0, sizeof st);

    rc = transact(OP_STATX, fd, (uint64_t) (uintptr_t) &st, NULL, (uint32_t) sizeof st, 0,
                  0);
    if (rc < 0)
        return rc;

    *out = st.size;

    return 0;
}

long __astia_fio_lseek(int fd, int64_t offset, int whence) {
    return astia_lseek(fd, offset, whence);
}

long __astia_fio_stat(const char* path, void* out, uint32_t length) {
    return transact(OP_STATX, -1, (uint64_t) (uintptr_t) out, path, length, 0, 0);
}

long __astia_fio_statat(int dirfd, const char* path, void* out, uint32_t length,
                        int flags) {
    return transact(OP_STATX, dirfd, (uint64_t) (uintptr_t) out, path, length,
                    flags & 0x100 ? STATX_NOFOLLOW : 0, 0);
}

long __astia_fio_lstat(const char* path, void* out, uint32_t length) {
    return transact(OP_STATX, -1, (uint64_t) (uintptr_t) out, path, length,
                    STATX_NOFOLLOW, 0);
}

long __astia_fio_fstat(int fd, void* out, uint32_t length) {
    return transact(OP_STATX, fd, (uint64_t) (uintptr_t) out, NULL, length, 0, 0);
}

long __astia_fio_mkdir(const char* path, int mode) {
    return transact(OP_MKDIRAT, -1, 0, path, 0, 0, (uint32_t) mode);
}

long __astia_fio_mkfifo(const char* path, int mode) {
    return transact(OP_MKFIFO, -1, 0, path, 0, 0, (uint32_t) mode);
}

long __astia_fio_mkfifoat(int dirfd, const char* path, int mode) {
    return transact(OP_MKFIFO, dirfd, 0, path, 0, 0, (uint32_t) mode);
}

long __astia_fio_chmod(const char* path, int mode) {
    return transact(OP_CHMOD, -1, 0, path, 0, 0, (uint32_t) mode);
}

long __astia_fio_fchmod(int fd, int mode) {
    return transact(OP_CHMOD, fd, 0, NULL, 0, 0, (uint32_t) mode);
}

long __astia_fio_fchmodat(int dirfd, const char* path, int mode, int nofollow) {
    return transact(OP_CHMOD, dirfd, 0, path, 0, nofollow ? STATX_NOFOLLOW : 0,
                    (uint32_t) mode);
}

long __astia_fio_chown(const char* path, unsigned int uid, unsigned int gid,
                       int nofollow) {
    return transact(OP_CHOWN, -1, gid, path, 0, nofollow ? STATX_NOFOLLOW : 0, uid);
}

long __astia_fio_fchown(int fd, unsigned int uid, unsigned int gid) {
    return transact(OP_CHOWN, fd, gid, NULL, 0, 0, uid);
}

long __astia_fio_fchownat(int dirfd, const char* path, unsigned int uid, unsigned int gid,
                          int nofollow) {
    return transact(OP_CHOWN, dirfd, gid, path, 0, nofollow ? STATX_NOFOLLOW : 0, uid);
}

long __astia_fio_utimensat(int dirfd, const char* path,
                           const struct astia_timespec times[2], int flags) {
    return transact(OP_UTIMENSAT, dirfd, (uint64_t) (uintptr_t) times, path, 0,
                    (uint32_t) flags, 0);
}

long __astia_fio_unlink(const char* path, int directory) {
    return transact(OP_UNLINKAT, -1, 0, path, 0, directory ? UNLINKAT_REMOVEDIR : 0, 0);
}

long __astia_fio_unlinkat(int dirfd, const char* path, int directory) {
    return transact(OP_UNLINKAT, dirfd, 0, path, 0, directory ? UNLINKAT_REMOVEDIR : 0,
                    0);
}

long __astia_fio_rename(const char* old_path, const char* new_path) {
    return transact(OP_RENAMEAT, -1, (uint64_t) (uintptr_t) new_path, old_path, 0, 0, 0);
}

long __astia_fio_renameat(int olddirfd, const char* old_path, int newdirfd,
                          const char* new_path) {
    return transact(OP_RENAMEAT, olddirfd, (uint64_t) (uintptr_t) new_path, old_path,
                    (uint32_t) newdirfd, 0, 0);
}

long __astia_fio_link(const char* old_path, const char* new_path) {
    return transact(OP_LINKAT, -1, (uint64_t) (uintptr_t) new_path, old_path, 0, 0, 0);
}

long __astia_fio_linkat(int olddirfd, const char* old_path, int newdirfd,
                        const char* new_path, int flags) {
    return transact(OP_LINKAT, olddirfd, (uint64_t) (uintptr_t) new_path, old_path,
                    (uint32_t) newdirfd, (uint32_t) flags, 0);
}

long __astia_fio_mkdirat(int dirfd, const char* path, int mode) {
    return transact(OP_MKDIRAT, dirfd, 0, path, 0, 0, (uint32_t) mode);
}

long __astia_fio_symlink(const char* target, const char* path) {
    size_t length = strlen(target);
    if (length > UINT32_MAX)
        return -EINVAL;

    return transact(OP_SYMLINKAT, -1, (uint64_t) (uintptr_t) path, target,
                    (uint32_t) length, 0, 0);
}

long __astia_fio_symlinkat(int dirfd, const char* target, const char* path) {
    size_t length = strlen(target);
    if (length > UINT32_MAX)
        return -EINVAL;

    return transact(OP_SYMLINKAT, dirfd, (uint64_t) (uintptr_t) path, target,
                    (uint32_t) length, 0, 0);
}

long __astia_fio_readlink(const char* path, char* buffer, size_t capacity) {
    if (capacity > UINT32_MAX)
        return -EINVAL;

    return transact(OP_READLINKAT, -1, (uint64_t) (uintptr_t) buffer, path,
                    (uint32_t) capacity, 0, 0);
}

long __astia_fio_readlinkat(int dirfd, const char* path, char* buffer, size_t capacity) {
    if (capacity > UINT32_MAX)
        return -EINVAL;

    return transact(OP_READLINKAT, dirfd, (uint64_t) (uintptr_t) buffer, path,
                    (uint32_t) capacity, 0, 0);
}

long __astia_fio_readdir(int fd, uint64_t index, astia_dirent* out) {
    return transact(OP_READDIR, fd, index, out, (uint32_t) sizeof *out,
                    ASTIA_AIO_READDIR_FD, 0);
}

long __astia_fio_readdir_batch(int fd, uint64_t index, astia_dirent* out,
                               uint32_t count) {
    if (out == NULL || count == 0 || count > UINT32_MAX / sizeof *out)
        return -EINVAL;

    return transact(OP_READDIR, fd, index, out, count * (uint32_t) sizeof *out,
                    ASTIA_AIO_READDIR_FD | ASTIA_AIO_READDIR_BATCH, 0);
}

__attribute__((weak)) long __astia_fio_ioctl(int fd, uint64_t request, void* arg,
                                             size_t length) {
    if (length > UINT32_MAX)
        return -EINVAL;

    return transact(OP_IOCTL, fd, request, arg, (uint32_t) length, 0, 0);
}

long __astia_fio_pipe(int fds[2]) {
    return transact(OP_PIPE, -1, 0, fds, 2u * sizeof(int), 0, 0);
}

long __astia_fio_socket(int domain, int type, int protocol) {
    return transact(OP_SOCKET, domain, 0, NULL, 0, (uint32_t) type, (uint32_t) protocol);
}

long __astia_fio_socketpair(int domain, int type, int protocol, int fds[2]) {
    return transact(OP_SOCKETPAIR, domain, 0, fds, 2 * sizeof(int), (uint32_t) type,
                    (uint32_t) protocol);
}

long __astia_fio_getsockopt(int fd, int level, int option, void* value, uint32_t capacity,
                            uint32_t* length) {
    return transact(OP_GETSOCKOPT, fd, (uint64_t) (uintptr_t) length, value, capacity,
                    (uint32_t) level, (uint32_t) option);
}

long __astia_fio_setsockopt(int fd, int level, int option, const void* value,
                            uint32_t length) {
    return transact(OP_SETSOCKOPT, fd, 0, value, length, (uint32_t) level,
                    (uint32_t) option);
}

long __astia_fio_getsockname(int fd, void* address, uint32_t length) {
    return transact(OP_GETSOCKNAME, fd, 0, address, length, 0, 0);
}

long __astia_fio_getpeername(int fd, void* address, uint32_t length) {
    return transact(OP_GETPEERNAME, fd, 0, address, length, 0, 0);
}

long __astia_fio_shutdown(int fd, int how) {
    return transact(OP_SHUTDOWN, fd, 0, NULL, 0, (uint32_t) how, 0);
}

long __astia_fio_bind(int fd, const void* address, uint32_t length) {
    return transact(OP_BIND, fd, 0, address, length, 0, 0);
}

long __astia_fio_listen(int fd, int backlog) {
    return transact(OP_LISTEN, fd, 0, NULL, 0, 0, (uint32_t) backlog);
}

long __astia_fio_accept(int fd, void* address, uint32_t* length) {
    astia_sockaddr* out = address;
    if (out == NULL)
        return transact(OP_ACCEPT, fd, 0, NULL, 0, 0, 0);

    if (length == NULL)
        return -EFAULT;

    out->len = *length;

    long rc = transact(OP_ACCEPT, fd, 0, out, 0, 0, 0);

    if (rc >= 0)
        *length = out->len;

    return rc;
}

long __astia_fio_connect(int fd, const void* address, uint32_t length) {
    return transact(OP_CONNECT, fd, 0, address, length, 0, 0);
}

long __astia_fio_send(int fd, const void* buf, size_t n, int flags) {
    if (n > UINT32_MAX)
        return -EINVAL;

    return __astia_aio_pipe_signal(
        transact(OP_SEND, fd, OFF_APPEND, buf, (uint32_t) n, 0, 0), flags);
}

long __astia_fio_recvfrom(int fd, void* buf, size_t n, int flags, void* addr,
                          uint32_t* alen);

long __astia_fio_recv(int fd, void* buf, size_t n, int flags) {
    if (n > UINT32_MAX)
        return -EINVAL;

    if (flags == 0)
        return transact(OP_RECV, fd, OFF_APPEND, buf, (uint32_t) n, 0, 0);

    /* OP_RECV is the generic read path and has no flag word.  A flagged
       recv (MSG_PEEK, ...) needs the socket opcode, and its source address
       is written to a scratch slot because recv() discards it. */
    astia_sockaddr source;
    uint32_t       capacity = sizeof source;

    return __astia_fio_recvfrom(fd, buf, n, flags, &source, &capacity);
}

long __astia_fio_sendto(int fd, const void* buf, size_t n, int flags, const void* addr,
                        uint32_t alen) {
    if (n > UINT32_MAX || alen != sizeof(astia_sockaddr))
        return -EINVAL;

    return __astia_aio_pipe_signal(
        transact(OP_SENDTO, fd, (uint64_t) (uintptr_t) addr, buf, (uint32_t) n, 0, 0),
        flags);
}

long __astia_fio_recvfrom(int fd, void* buf, size_t n, int flags, void* addr,
                          uint32_t* alen) {
    if (n > UINT32_MAX || !addr || !alen)
        return -EINVAL;

    return transact(OP_RECVFROM, fd, (uint64_t) (uintptr_t) addr, buf, (uint32_t) n, 0,
                    (uint32_t) flags);
}

long __astia_fio_sendmsg(int fd, const void* buf, size_t n,
                         const struct __astia_socket_msghdr* header) {
    if (n > UINT32_MAX || header == NULL)
        return -EINVAL;

    return __astia_aio_pipe_signal(transact(OP_SENDMSG, fd, (uint64_t) (uintptr_t) header,
                                            buf, (uint32_t) n, header->flags, 0),
                                   header->flags);
}

long __astia_fio_recvmsg(int fd, void* buf, size_t n,
                         struct __astia_socket_msghdr* header) {
    if (n > UINT32_MAX || header == NULL)
        return -EINVAL;

    return transact(OP_RECVMSG, fd, (uint64_t) (uintptr_t) header, buf, (uint32_t) n,
                    header->flags, 0);
}

long __astia_fio_dup(int fd) {
    return transact(OP_DUP, fd, 0, NULL, 0, 0, 0);
}

long __astia_fio_dup2(int old_fd, int new_fd) {
    return transact(OP_DUP2, old_fd, (uint64_t) (uint32_t) new_fd, NULL, 0, 0, 0);
}

long __astia_fio_fcntl(int fd, int command, unsigned int argument) {
    return transact(OP_FCNTL, fd, 0, NULL, 0, (uint32_t) command, argument);
}

long __astia_fio_fcntl_lock(int fd, int command, void* lock, size_t size) {
    if (size > UINT32_MAX)
        return -EINVAL;

    return transact(OP_FCNTL, fd, 0, lock, (uint32_t) size, (uint32_t) command, 0);
}

long __astia_fio_sleep(uint64_t nanoseconds, uint64_t* remaining_nanoseconds) {
    return transact(OP_SLEEP, -1, nanoseconds, remaining_nanoseconds,
                    remaining_nanoseconds == NULL ? 0 : sizeof *remaining_nanoseconds, 0,
                    0);
}

long __astia_fio_sleep_absolute(uint64_t deadline_nanoseconds) {
    return transact(OP_SLEEP, -1, deadline_nanoseconds, NULL, 0, SLEEP_ABSOLUTE, 0);
}

/* A ring reference held across a long operation such as poll().
 *
 * The thread-local handle alone does not keep a ring alive: another thread
 * (or a signal handler) can release the last registered handle while this
 * call is parked, and that release would unmap the ring under a local
 * pointer the call still holds (#167).  Taking a reference for the duration
 * defers the final release until after the ring is no longer touched. */
typedef struct {
    astia_rings* ring;
    uint64_t     epoch;
    int          held;
} fio_ring_ref;

static void fio_ring_ref_leave(fio_ring_ref* ref) {
    if (ref->held)
        __astia_fio_ring_unpin(ref->ring, ref->epoch);
}

static fio_ring_ref fio_ring_ref_enter(astia_rings* ring, uint64_t epoch) {
    fio_ring_ref ref = {ring, epoch, 0};

    if (ring != NULL && epoch != 0 && __astia_fio_ring_pin(ring, epoch) == 0)
        ref.held = 1;

    return ref;
}

long __astia_fio_poll(struct pollfd* fds, size_t count, int timeout_ms) {
    fio_ring_use_guard use __attribute__((cleanup(fio_ring_use_leave))) =
        fio_ring_use_enter();

    struct fio_cq_state* state = cq_state();
    astia_rings*         r;
    uint64_t             tags[IO_MAX_ENTRIES];
    uint64_t             cancel_tags[IO_MAX_ENTRIES];

    unsigned char pending[IO_MAX_ENTRIES] = {0};

    uint64_t sleep_tag = 0;

    size_t   submitted = 0, pending_count = 0, ready_count = 0;
    size_t   cancel_count = 0, cancel_submitted = 0, cancel_acks = 0;
    size_t   active        = 0;
    long     rc            = 0;
    long     wait_error    = 0;
    int      sleep_pending = 0;
    int      stop          = 0;
    int      probe         = timeout_ms == 0;
    unsigned idle          = 0;

    if ((count != 0 && fds == NULL) || count > IO_MAX_ENTRIES || timeout_ms < -1)
        return -EINVAL;

    for (size_t i = 0; i < count; ++i) {
        fds[i].revents = 0;

        if (fds[i].fd >= 0)
            ++active;
    }

    if (active > RING_ENTRIES - (timeout_ms > 0 ? 1u : 0u))
        return -EINVAL;

    if (active == 0) {
        if (timeout_ms == 0)
            return 0;

        return __astia_fio_sleep(
            timeout_ms < 0 ? UINT64_MAX : (uint64_t) (unsigned) timeout_ms * 1000000ull,
            NULL);
    }

    rc = ring_ensure();
    if (rc < 0)
        return rc;

    if (g_inflight != 0) {
        rc = settle();
        if (rc < 0)
            return rc;
    }

    r = g_ring;

    /* Hold the ring for the whole call: a release from another carrier
       must not tear it down while this wait still uses its header. */
    fio_ring_ref ring_ref __attribute__((cleanup(fio_ring_ref_leave))) =
        fio_ring_ref_enter(r, g_ring_epoch);

    for (size_t i = 0; i < count; ++i) {
        astia_sqe* s;

        if (fds[i].fd < 0)
            continue;

        s = astia_sqe_slot(r);
        if (s == NULL) {
            rc = -EBUSY;

            goto cancel;
        }

        tags[i]    = ++g_tag;
        pending[i] = 1;

        ++pending_count;
        memset(s, 0, sizeof *s);

        s->op        = OP_POLL_ADD;
        s->fd        = fds[i].fd;
        s->aux       = (uint32_t) (unsigned short) fds[i].events;
        s->user_data = tags[i];

        astia_sq_publish(r, 1);
        ++submitted;
    }

    if (timeout_ms > 0) {
        astia_sqe* s = astia_sqe_slot(r);
        if (s == NULL) {
            rc = -EBUSY;

            goto cancel;
        }

        sleep_tag     = ++g_tag;
        sleep_pending = 1;

        ++pending_count;
        memset(s, 0, sizeof *s);

        s->op        = OP_SLEEP;
        s->fd        = -1;
        s->offset    = (uint64_t) (unsigned) timeout_ms * 1000000ull;
        s->user_data = sleep_tag;

        astia_sq_publish(r, 1);
        ++submitted;
    }

    rc = fio_submit(r, (uint32_t) submitted);
    if (rc < 0)
        goto cancel;

    if ((size_t) rc != submitted) {
        rc = -EBUSY;

        goto cancel;
    }

    while (!stop && pending_count != 0) {
        astia_cqe* c;

        int blocked = 0;

        fio_cq_lock(state);

        while (!stop && (c = astia_cq_peek(r)) != NULL) {
            int matched = 0;

            for (size_t i = 0; i < count; ++i) {
                if (pending[i] && tags[i] == c->user_data) {
                    pending[i] = 0;

                    --pending_count;

                    if (c->result < 0) {
                        if (wait_error == 0)
                            wait_error = c->result;
                    }
                    else {
                        fds[i].revents = (short) c->result;

                        if (c->result != 0) {
                            ++ready_count;

                            if (!probe)
                                stop = 1;
                        }
                    }

                    matched = 1;

                    break;
                }
            }

            if (!matched && sleep_pending && sleep_tag == c->user_data) {
                sleep_pending = 0;

                --pending_count;

                if (c->result < 0 && wait_error == 0)
                    wait_error = c->result;

                stop    = 1;
                matched = 1;
            }

            if (!matched &&
                !fio_deferred_put(state, r, ring_ref.epoch, c->user_data, c->result)) {
                blocked = 1;

                break;
            }

            astia_cq_consume(r, 1);

            idle = 0;
        }

        fio_cq_unlock(state);

        if (probe && !blocked) {
            /* The submit kick ran every handler inline, so a descriptor
               still parked has no event pending: reap it via the cancel
               path instead of waiting for readiness that is not there. */
            break;
        }

        if (blocked || !stop) {
            rc = fio_submit(r, 0);
            if (rc < 0)
                goto cancel;

            fio_ring_wait(&idle, r);
        }
    }

cancel:

    for (size_t i = 0; i < count; ++i) {
        if (!pending[i])
            continue;

        for (;;) {
            astia_sqe* s = astia_sqe_slot(r);
            if (s != NULL) {
                memset(s, 0, sizeof *s);

                s->op                       = OP_CANCEL;
                s->offset                   = tags[i];
                s->user_data                = ++g_tag;
                cancel_tags[cancel_count++] = s->user_data;

                astia_sq_publish(r, 1);
                break;
            }

            rc = fio_submit(r, 0);
            if (rc < 0)
                goto cancel_wait;

            fio_ring_wait(&idle, r);
        }
    }

    if (sleep_pending) {
        for (;;) {
            astia_sqe* s = astia_sqe_slot(r);
            if (s != NULL) {
                memset(s, 0, sizeof *s);

                s->op                       = OP_CANCEL;
                s->offset                   = sleep_tag;
                s->user_data                = ++g_tag;
                cancel_tags[cancel_count++] = s->user_data;

                astia_sq_publish(r, 1);
                break;
            }

            rc = fio_submit(r, 0);
            if (rc < 0)
                goto cancel_wait;

            fio_ring_wait(&idle, r);
        }
    }

cancel_wait:

    while (cancel_submitted < cancel_count || pending_count != 0 ||
           cancel_acks < cancel_count) {
        if (cancel_submitted < cancel_count) {
            rc = fio_submit(r, (uint32_t) (cancel_count - cancel_submitted));
            if (rc < 0)
                break;

            cancel_submitted += (size_t) rc;
        }

        astia_cqe* c;

        int blocked = 0;

        fio_cq_lock(state);

        while ((c = astia_cq_peek(r)) != NULL) {
            int matched = 0;

            for (size_t i = 0; i < count; ++i) {
                if (pending[i] && tags[i] == c->user_data) {
                    pending[i] = 0;

                    --pending_count;

                    /*
                     * The wait already stopped on the first readiness
                     * completion.  A later positive poll result can race the
                     * cancellation of the remaining POLL_ADD operations; it
                     * belongs to the canceled wait, not to this poll call.
                     */
                    if (c->result < 0 && c->result != -ECANCELED && wait_error == 0)
                        wait_error = c->result;

                    matched = 1;

                    break;
                }
            }

            if (!matched && sleep_pending && sleep_tag == c->user_data) {
                sleep_pending = 0;

                --pending_count;

                if (c->result < 0 && c->result != -ECANCELED && wait_error == 0)
                    wait_error = c->result;

                matched = 1;
            }

            if (!matched) {
                for (size_t i = 0; i < cancel_count; ++i) {
                    if (cancel_tags[i] == c->user_data) {
                        ++cancel_acks;

                        matched = 1;

                        break;
                    }
                }
            }

            if (!matched &&
                !fio_deferred_put(state, r, ring_ref.epoch, c->user_data, c->result)) {
                blocked = 1;

                break;
            }

            astia_cq_consume(r, 1);

            idle = 0;
        }

        fio_cq_unlock(state);

        if (!blocked && cancel_submitted == cancel_count && pending_count == 0 &&
            cancel_acks == cancel_count)
            break;

        (void) fio_submit(r, 0);
        fio_ring_wait(&idle, r);
    }

    if (rc < 0 && ready_count == 0)
        return rc;

    if (wait_error < 0 && ready_count == 0)
        return wait_error;

    return (long) ready_count;
}

long __astia_fio_eventfd(unsigned int initial_value, int flags) {
    if ((flags & ~(ASTIA_EFD_NONBLOCK | ASTIA_EFD_CLOEXEC)) != 0)
        return -EINVAL;

    return transact(OP_EVENTFD_CREATE, -1, (uint64_t) initial_value, NULL, 0,
                    (uint32_t) flags, 0);
}

/* Reset this thread's aio state after thread creation.
 *
 * The kernel starts a new thread with a clone of its creator's TLS image, so
 * the thread-local aio state below is inherited, not fresh.  A ring slot is
 * process-owned and may legitimately be shared, but the tag counter is
 * per-thread while tags are matched per ring: an inherited ring pointer with
 * a copied tag counter submits duplicate tags to one ring and routes
 * completions to the wrong waiter.  Start the thread on its own ring.
 *
 * The ring handles stay: they are process state and the creator still owns
 * them.  The shared CQ state is left alone for the same reason - only the
 * thread-local signal CQ state is reset here. */
void __astia_fio_thread_init(void) {
    g_ring               = NULL;
    g_ring_epoch         = 0;
    g_inflight           = 0;
    g_tag                = 0;
    g_signal_ring        = NULL;
    g_signal_ring_epoch  = 0;
    g_signal_tag         = 0;
    g_signal_inflight    = 0;
    g_signal_transaction = 0;
    g_ring_in_use        = 0;

    g_ring_destroy_pending_count = 0;

    fio_cq_reset(&g_signal_cq_state);
}

void __astia_fio_after_fork(void) {
    /* The ring's user alias belongs to the parent address space.  The child
       inherits libc data through CoW, so it must acquire its own ring before
       issuing any I/O.  Drop the handles without detaching them and forget
       the inherited registry: the child owns no ring, and detaching would
       release the parent's rings out from under it. */
    ring_handles_forget();

    g_ring               = NULL;
    g_ring_epoch         = 0;
    g_inflight           = 0;
    g_tag                = 0;
    g_signal_ring        = NULL;
    g_signal_ring_epoch  = 0;
    g_signal_tag         = 0;
    g_signal_inflight    = 0;
    g_signal_transaction = 0;
    g_ring_in_use        = 0;

    g_ring_destroy_pending_count = 0;

    fio_cq_reset(&g_cq_state);
    fio_cq_reset(&g_signal_cq_state);

#ifndef ASTIA_FIO_RING_TEST
    /* The notification owner is process state inherited through CoW, and
       so is an install in flight in another thread at fork time.  Drop the
       inherited classification and let the child resolve it again against
       its own (inherited) disposition: fio_aio_notify_install() recognises
       our handler by address, so a child that inherited it stays OURS
       while one that inherited an application handler becomes FOREIGN. */
    __atomic_store_n(&g_aio_notify_owner, FIO_NOTIFY_UNKNOWN, __ATOMIC_RELEASE);
#endif

    __astia_aio_after_fork();
}

#ifdef ASTIA_FIO_RING_TEST

size_t __astia_fio_test_deferred_count(void) {
    struct fio_cq_state* state = &g_cq_state;

    size_t count;

    fio_cq_lock(state);

    count = state->count;

    fio_cq_unlock(state);

    return count;
}

int __astia_fio_test_deferred_take(astia_rings* ring, uint64_t epoch, uint64_t tag,
                                   long* result) {
    struct fio_cq_state* state = &g_cq_state;

    int taken;

    fio_cq_lock(state);

    taken = fio_deferred_take(state, ring, epoch, tag, result);

    fio_cq_unlock(state);

    return taken;
}

int __astia_fio_test_deferred_put(astia_rings* ring, uint64_t epoch, uint64_t tag,
                                  long result) {
    struct fio_cq_state* state = &g_cq_state;

    int put;

    fio_cq_lock(state);

    put = fio_deferred_put(state, ring, epoch, tag, (int32_t) result);

    fio_cq_unlock(state);

    return put;
}

void __astia_fio_test_deferred_reset(void) {
    fio_cq_lock(&g_cq_state);

    g_cq_state.count = 0;

    fio_cq_unlock(&g_cq_state);
}

void __astia_fio_test_signal_deferred_put(astia_rings* ring, uint64_t epoch, uint64_t tag,
                                          long result) {
    fio_cq_lock(&g_signal_cq_state);

    (void) fio_deferred_put(&g_signal_cq_state, ring, epoch, tag, (int32_t) result);

    fio_cq_unlock(&g_signal_cq_state);
}

int __astia_fio_test_signal_deferred_take(astia_rings* ring, uint64_t epoch, uint64_t tag,
                                          long* result) {
    int taken;

    fio_cq_lock(&g_signal_cq_state);

    taken = fio_deferred_take(&g_signal_cq_state, ring, epoch, tag, result);

    fio_cq_unlock(&g_signal_cq_state);

    return taken;
}

void __astia_fio_test_destroy_ring(astia_rings* ring) {
    fio_destroy_ring(ring);
}

void __astia_fio_test_forget_tls_ring(void) {
    g_ring       = NULL;
    g_ring_epoch = 0;

    ring_handles_forget();
}

unsigned __astia_fio_test_wait_count(void) {
    return g_test_waits;
}

void __astia_fio_test_wait_reset(void) {
    g_test_waits = 0;
}

/* What the SIGAIO handler does, without a signal: the fixture calls this
   when it delivers a completion while a waiter is parked. */
void __astia_fio_test_notify(void) {
    fio_aio_notify();
}

uint32_t __astia_fio_test_notify_word(void) {
    __asm__ volatile("" ::: "memory");

    return g_aio_notify_word;
}

void __astia_fio_test_notify_reset(void) {
    __asm__ volatile("" ::: "memory");

    g_aio_notify_word = 0;

    __asm__ volatile("" ::: "memory");
}

/* Fixtures that never park need not provide the park hook. */
__attribute__((weak)) long fio_test_ring_park(volatile uint32_t* word,
                                              uint32_t           expected) {
    (void) word;
    (void) expected;

    return 0;
}

#endif
