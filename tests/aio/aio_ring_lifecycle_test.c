#define _POSIX_C_SOURCE 200809L

#include <astia/api/aio.h>

#include "internal/aio_ring_port.h"
#include "internal/file_port.h"
#include "support/check.h"
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <aio.h>
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    pool_slots      = 4,
    ring_entries    = 64,
    ring_cq_entries = 128,
    exec_cycles     = 256,
    fork_cycles     = 128,
    page_bytes      = 4096,
    deferred_max    = ring_entries,
};

struct test_ring {
    astia_rings   header;
    astia_sq_ring sq;
    astia_cq_ring cq;
    astia_sqe     sqes[ring_entries];
    astia_cqe     cqes[ring_cq_entries];
};

/* The ring sits on its own pages so a released slot can be made
   inaccessible without touching the pool bookkeeping around it. */
struct fake_slot {
    int used;
    int guarded;
    _Alignas(page_bytes) struct test_ring ring;
};

struct fake_pool {
    struct fake_slot slots[pool_slots];
    int              live;
    int              setups;
    int              destroys;
    int              max_live;
    int              invalid_destroys;
};

static struct fake_pool* g_pool;
static int32_t           g_result;

/* The ring the fixture handed out last, and the SQEs a deferred kick took
   off the queue without completing.  A park delivers them: the wait path
   runs between the kick and the completion, which is where a fork or an
   exec on this thread can release the ring out from under it. */
static astia_rings* g_active_ring;
static astia_sqe    g_deferred[deferred_max];
static size_t       g_deferred_count;
static int          g_defer_kick;
static int          g_fork_in_park;
static int          g_unpin_in_park;
static int          g_park_calls;
static int          g_after_fork_destroys = -1;
static int          g_after_fork_live     = -1;

static long test_read(void);

/* When set, a destroyed ring is poisoned and its pages are made
   inaccessible, modelling the kernel unmapping the ring and reusing the
   slot for another owner. */
static int g_poison_destroy;

extern long syscall(long number, ...);

extern _Thread_local unsigned int __astia_signal_handler_depth;

static size_t ring_guard_span(void) {
    return (sizeof(struct test_ring) + page_bytes - 1) / page_bytes * page_bytes;
}

static void ring_guard_set(struct fake_slot* slot, int enabled) {
    if (slot->guarded == enabled)
        return;

    (void) syscall(SYS_mprotect, (long) &slot->ring, (long) ring_guard_span(),
                   (long) (enabled ? PROT_NONE : (PROT_READ | PROT_WRITE)));

    slot->guarded = enabled;
}

static void ring_init(struct test_ring* ring) {
    memset(ring, 0, sizeof *ring);

    ring->header.sq_entries = ring_entries;
    ring->header.cq_entries = ring_cq_entries;
    ring->header.sq_off     = (uint32_t) offsetof(struct test_ring, sq);
    ring->header.cq_off     = (uint32_t) offsetof(struct test_ring, cq);
    ring->header.sqes_off   = (uint32_t) offsetof(struct test_ring, sqes);
    ring->header.cqes_off   = (uint32_t) offsetof(struct test_ring, cqes);

    ring->sq.mask    = ring_entries - 1;
    ring->sq.entries = ring_entries;
    ring->cq.mask    = ring_cq_entries - 1;
    ring->cq.entries = ring_cq_entries;
}

static void pool_reset(void) {
    for (int i = 0; i < pool_slots; ++i) {
        ring_guard_set(&g_pool->slots[i], 0);
    }

    memset(g_pool, 0, sizeof *g_pool);

    g_result = 0;

    g_active_ring         = NULL;
    g_deferred_count      = 0;
    g_defer_kick          = 0;
    g_fork_in_park        = 0;
    g_unpin_in_park       = 0;
    g_park_calls          = 0;
    g_after_fork_destroys = -1;
    g_after_fork_live     = -1;
}

static void reset_state(void) {
    __astia_fio_prepare_exec();

    pool_reset();
}

long fio_test_ring_setup(uint32_t entries, astia_rings** out) {
    (void) entries;

    if (out == NULL)
        return -EINVAL;

    for (int i = 0; i < pool_slots; ++i) {
        struct fake_slot* slot = &g_pool->slots[i];

        if (slot->used)
            continue;

        ring_guard_set(slot, 0);
        ring_init(&slot->ring);

        slot->used = 1;

        ++g_pool->live;
        ++g_pool->setups;

        if (g_pool->live > g_pool->max_live)
            g_pool->max_live = g_pool->live;

        *out = &slot->ring.header;

        g_active_ring = *out;

        return 0;
    }

    return -ENFILE;
}

long fio_test_ring_destroy(astia_rings* ring) {
    for (int i = 0; i < pool_slots; ++i) {
        struct fake_slot* slot = &g_pool->slots[i];

        if (slot->used && &slot->ring.header == ring) {
            slot->used = 0;

            --g_pool->live;
            ++g_pool->destroys;

            /* Model the kernel unmapping the ring: the header is dead, and a
               stale reader must not find a completion through it.  Reuse
               re-initialises the slot in fio_test_ring_setup(). */
            memset(&slot->ring, 0, sizeof slot->ring);

            if (g_poison_destroy) {
                /* A stale handle must not even be able to read cq_off: poison
                   it and make the header inaccessible, so a missed
                   invalidation faults instead of quietly reporting
                   EINPROGRESS. */
                slot->ring.header.cq_off = 0xdeadbeef;

                ring_guard_set(slot, 1);
            }

            return 0;
        }
    }

    ++g_pool->invalid_destroys;

    return -EINVAL;
}

long fio_test_ring_submit(astia_rings* ring, uint32_t entries) {
    astia_sq_ring* sq   = astia_rings_sq(ring);
    astia_cq_ring* cq   = astia_rings_cq(ring);
    uint32_t       head = __atomic_load_n(&sq->head, __ATOMIC_RELAXED);
    uint32_t       tail = __atomic_load_n(&sq->tail, __ATOMIC_ACQUIRE);

    size_t count = 0;

    /* A deferred kick consumes its SQEs but withholds the completions: the
       waiter parks first, exactly like a device that has not finished yet. */
    if (g_defer_kick) {
        g_defer_kick = 0;

        while (count < entries && head != tail) {
            g_deferred[g_deferred_count++] = astia_rings_sqes(ring)[head & sq->mask];

            __atomic_store_n(&sq->head, head + 1, __ATOMIC_RELEASE);
            ++head;

            ++count;
        }

        return (long) count;
    }

    while (count < entries && head != tail) {
        const astia_sqe sqe = astia_rings_sqes(ring)[head & sq->mask];

        __atomic_store_n(&sq->head, head + 1, __ATOMIC_RELEASE);
        ++head;

        uint32_t ctail = __atomic_load_n(&cq->tail, __ATOMIC_RELAXED);

        astia_cqe* cqe = &astia_rings_cqes(ring)[ctail & cq->mask];

        cqe->user_data = sqe.user_data;
        cqe->result    = g_result;
        cqe->flags     = 0;

        __atomic_store_n(&cq->tail, ctail + 1, __ATOMIC_RELEASE);

        ++count;
    }

    return (long) count;
}

long fio_test_ring_yield(void) {
    return 0;
}

long fio_test_ring_park(volatile uint32_t* word, uint32_t expected) {
    (void) word;
    (void) expected;

    ++g_park_calls;

    astia_rings* ring = g_active_ring;

    if (g_unpin_in_park) {
        g_unpin_in_park = 0;

        const uint64_t epoch = __astia_fio_aio_epoch();

        CHECK(epoch != 0);

        /* Model a cached AIO slot: it pins the ring, then the thread's TLS
           handle is released (exec carrier clearing), and finally the slot
           unpins.  Without a reference held by the in-flight poll that last
           unpin destroys the ring the wait is still using. */
        CHECK(__astia_fio_ring_pin(ring, epoch) == 0);

        __astia_fio_prepare_exec();

        /* Bracketed AIO call: exec preparation must not detach the ring. */
        CHECK(g_pool->destroys == 0);
        CHECK(g_pool->live == 1);

        __astia_fio_ring_unpin(ring, epoch);

        if (g_pool->destroys != 0) {
            CHECK(g_pool->destroys == 0);

            (void) fflush(stdout);

            syscall(SYS_exit, (long) 1);
        }
    }
    else if (g_fork_in_park) {
        g_fork_in_park = 0;

        const uint32_t canary = ring->resv0 = 0x51a1c0de;

        /* Fork from inside the wait, the shape a signal handler produces: the
           wait's local ring pointer is live on this stack when fork() runs.
           prepare_fork() must leave that ring alone; the child drops its
           inherited handles and uses a ring of its own.  The host has no Astia
           fork syscall, so run the libc preparation step and then a raw host
           fork, exactly the order process.c uses. */
        __astia_fio_prepare_fork();

        /* The wait still owns the ring: preparation must not have released it. */
        CHECK(g_pool->destroys == 0);
        CHECK(g_pool->live == 1);

        pid_t pid = (pid_t) syscall(SYS_fork);

        CHECK(pid >= 0);

        if (pid == 0) {
            __astia_fio_after_fork();

            int ok = test_read() == 0;

            __astia_fio_prepare_exec();

            syscall(SYS_exit, ok ? (long) 0 : (long) 1);
        }

        int status = 0;

        CHECK(syscall(SYS_wait4, (long) pid, &status, (long) 0, (long) 0) == pid);
        CHECK(status == 0);

        g_after_fork_destroys = g_pool->destroys;
        g_after_fork_live     = g_pool->live;

        /* A ring destroyed under the wait must not be resumed on: report the
           failure and stop instead of dereferencing it after park returns. */
        if (g_pool->destroys != 1 || g_pool->live != 1 || ring->resv0 != canary) {
            CHECK(g_pool->destroys == 1);
            CHECK(g_pool->live == 1);
            CHECK(ring->resv0 == canary);

            (void) fflush(stdout);

            syscall(SYS_exit, (long) 1);
        }
    }
    else {
        return -1;
    }

    for (size_t i = 0; i < g_deferred_count; ++i) {
        astia_cq_ring* cq   = astia_rings_cq(ring);
        uint32_t       tail = __atomic_load_n(&cq->tail, __ATOMIC_RELAXED);

        astia_cqe* cqe = &astia_rings_cqes(ring)[tail & cq->mask];

        cqe->user_data = g_deferred[i].user_data;
        cqe->result    = g_deferred[i].op == OP_POLL_ADD ? 1 : 0;
        cqe->flags     = 0;

        __atomic_store_n(&cq->tail, tail + 1, __ATOMIC_RELEASE);
    }

    g_deferred_count = 0;

    return 0;
}

static long test_read(void) {
    unsigned char byte = 0;

    return __astia_fio_read(1, 0, &byte, sizeof byte);
}

static long test_signal_read(void) {
    long rc;

    ++__astia_signal_handler_depth;

    rc = test_read();

    --__astia_signal_handler_depth;

    return rc;
}

static void test_exec_tears_down_both_rings(void) {
    reset_state();

    CHECK(test_read() == 0);
    CHECK(g_pool->live == 1);

    CHECK(test_signal_read() == 0);
    CHECK(g_pool->live == 2);
    CHECK(g_pool->setups == 2);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 0);
    CHECK(g_pool->destroys == 2);
    CHECK(g_pool->invalid_destroys == 0);

    CHECK(test_read() == 0);
    CHECK(g_pool->live == 1);
    CHECK(g_pool->setups == 3);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 0);
}

static void test_fork_child_resets_without_touching_parent(void) {
    reset_state();

    CHECK(test_read() == 0);
    CHECK(test_signal_read() == 0);

    int parent_live = g_pool->live;

    CHECK(parent_live == 2);

    __astia_fio_after_fork();

    CHECK(g_pool->live == parent_live);
    CHECK(g_pool->destroys == 0);

    CHECK(test_read() == 0);
    CHECK(g_pool->live == parent_live + 1);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == parent_live);
    CHECK(g_pool->destroys == 1);
    CHECK(g_pool->invalid_destroys == 0);
}

/* The AIO slot table is process-wide: aio_read() caches the submitting
   thread's ring handle there.  When that ring is released (exec prep) the
   cached handle must be invalidated - a later aio_error() must complete with
   EINVAL instead of reading cq_off from the destroyed mapping (#951).  The
   probe runs in a child so a stale dereference is observable without
   corrupting the shared test state. */
static void test_aio_slot_does_not_deref_released_ring(void) {
    struct aiocb cb = {0};

    char byte = 'x';

    reset_state();

    g_result = 1;

    cb.aio_fildes = 1;
    cb.aio_buf    = &byte;
    cb.aio_nbytes = 1;

    CHECK(aio_read(&cb) == 0);
    CHECK(g_pool->live == 1);

    g_poison_destroy = 1;

    __astia_fio_prepare_exec();

    g_poison_destroy = 0;

    /* The only handle is gone; the slot cached it, but must no longer name
       it.  A stale read of the poisoned header yields EINPROGRESS instead of
       the pinned EINVAL. */
    CHECK(g_pool->live == 0);
    CHECK(g_pool->destroys == 1);

    pid_t pid = (pid_t) syscall(SYS_fork);

    CHECK(pid >= 0);

    if (pid == 0)
        syscall(SYS_exit, aio_error(&cb) == EINVAL ? 0 : 1);

    int status = 0;

    CHECK(syscall(SYS_wait4, (long) pid, &status, (long) 0, (long) 0) == pid);

    if (WIFSIGNALED(status))
        printf("aio_error() dereferenced the released ring: child died with signal %d\n",
               WTERMSIG(status));

    CHECK(!WIFSIGNALED(status));
    CHECK(WIFEXITED(status));
    CHECK(WEXITSTATUS(status) == 0);

    /* Free the invalidated slot for the following tests. */
    (void) aio_return(&cb);
}

/* The child must not wait on a tag the parent left pending: the deferred CQ
   table is process state inherited through CoW, and __astia_fio_after_fork()
   resets it before the child acquires its own ring. */
static void test_fork_child_drops_parent_deferred_tags(void) {
    astia_rings* ring  = NULL;
    uint64_t     epoch = 0;

    long result = 0;

    reset_state();

    CHECK(test_read() == 0);
    CHECK(__astia_fio_aio_context((void**) &ring) == 0);
    CHECK(ring != NULL);

    epoch = __astia_fio_aio_epoch();

    CHECK(epoch != 0);

    CHECK(__astia_fio_test_deferred_put(ring, epoch, 0x7d, 1) == 1);
    CHECK(__astia_fio_test_deferred_count() == 1);

    __astia_fio_after_fork();

    CHECK(__astia_fio_test_deferred_count() == 0);
    CHECK(__astia_fio_test_deferred_take(ring, epoch, 0x7d, &result) == 0);
}

static void test_repeated_exec_cycles_stay_bounded(void) {
    reset_state();

    for (int i = 0; i < exec_cycles; ++i) {
        CHECK(test_read() == 0);
        CHECK(test_signal_read() == 0);

        __astia_fio_prepare_exec();

        CHECK(g_pool->live == 0);
        CHECK(g_pool->max_live <= pool_slots);
    }

    CHECK(g_pool->setups == exec_cycles * 2);
    CHECK(g_pool->destroys == exec_cycles * 2);
    CHECK(g_pool->invalid_destroys == 0);
}

static void test_repeated_fork_exec_cycles_stay_bounded(void) {
    reset_state();

    CHECK(test_read() == 0);
    CHECK(test_signal_read() == 0);

    const int live_at_start = g_pool->live;

    CHECK(live_at_start == 2);

    for (int i = 0; i < fork_cycles; ++i) {
        pid_t pid = (pid_t) syscall(SYS_fork);

        CHECK(pid >= 0);

        if (pid == 0) {
            /* Child: detach the inherited handles, use a ring of its own,
               then release it again.  The parent's rings must stay live. */
            __astia_fio_after_fork();

            int ok = g_pool->live == live_at_start && test_read() == 0;

            __astia_fio_prepare_exec();

            ok = ok && g_pool->live == live_at_start;

            syscall(SYS_exit, ok ? (long) 0 : (long) 1);
        }

        int status = 0;

        CHECK(syscall(SYS_wait4, (long) pid, &status, (long) 0, (long) 0) == pid);
        CHECK(status == 0);
        CHECK(g_pool->live == live_at_start);
        CHECK(g_pool->invalid_destroys == 0);
    }

    CHECK(g_pool->max_live <= live_at_start + 1);
}

/* _Exit does not tear the ring down in libc: the kernel's io_exit_process()
   releases every slot the process owns.  A libc-level destroy here would be a
   second teardown of the same slot.  The child below exits through the raw ABI
   syscall (as __astia_process_exit does), so the shared pool proves whether the
   libc-side handles were destroyed before the process vanished. */
static void test_exit_release_is_kernel_owned(void) {
    reset_state();

    pid_t pid = (pid_t) syscall(SYS_fork);

    CHECK(pid >= 0);

    if (pid == 0) {
        if (test_read() == 0 && test_signal_read() == 0)
            syscall(SYS_exit, (long) 0);

        syscall(SYS_exit, (long) 1);
    }

    int status = 0;

    CHECK(pid > 0);

    if (pid > 0) {
        CHECK(syscall(SYS_wait4, (long) pid, &status, (long) 0, (long) 0) == pid);
        CHECK(status == 0);
    }

    CHECK(g_pool->live == 2);
    CHECK(g_pool->destroys == 0);
}

/* Fork while this thread is parked inside poll's wait.  The wait keeps a
   local ring pointer on the stack, so the fork path must not release that
   ring: the child owns none of it and lazily acquires its own.  This is the
   destroy-then-reuse shape of #167/#951 - a payload whose archive released
   the ring from prepare_fork() faults at astia_rings_cq() when the wait
   resumes. */
static void test_fork_during_poll_wait_keeps_parent_ring(void) {
    struct pollfd fd = {0};

    reset_state();

    fd.fd     = 1;
    fd.events = POLLIN;

    g_defer_kick   = 1;
    g_fork_in_park = 1;

    CHECK(__astia_fio_poll(&fd, 1, -1) == 1);
    CHECK((fd.revents & POLLIN) != 0);
    CHECK(g_park_calls == 1);
    CHECK(g_after_fork_destroys == 1);
    CHECK(g_after_fork_live == 1);
    CHECK(g_pool->live == 1);
    CHECK(g_pool->invalid_destroys == 0);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 0);
}

/* A cached AIO slot can be the last registered user of a ring: it pins the
   ring, the thread's TLS handle is released (exec carrier clearing), and the
   slot unpins.  A poll waiting on that ring must hold a reference of its own,
   or the unpin destroys the mapping and the next CQ peek faults at cq_off. */
static void test_last_unpin_during_poll_wait_keeps_ring(void) {
    struct pollfd fd = {0};

    reset_state();

    fd.fd     = 1;
    fd.events = POLLIN;

    g_defer_kick    = 1;
    g_unpin_in_park = 1;

    CHECK(__astia_fio_poll(&fd, 1, -1) == 1);
    CHECK((fd.revents & POLLIN) != 0);
    CHECK(g_park_calls == 1);

    /* The slot's unpin no longer destroys the ring under the wait, and the
       reference poll held is released on return; the thread handle remains
       because preparation was skipped while in use. */
    CHECK(g_pool->destroys == 0);
    CHECK(g_pool->live == 1);

    __astia_fio_prepare_exec();

    CHECK(g_pool->destroys == 1);
    CHECK(g_pool->live == 0);
    CHECK(g_pool->invalid_destroys == 0);
}

/* A carrier that was pinned against an old ring must not drop the last user
   of a *new* ring that reuses the same address: unpin matches the epoch too. */
static void test_stale_unpin_does_not_destroy_reused_ring(void) {
    reset_state();

    CHECK(test_read() == 0);

    astia_rings*   first       = g_active_ring;
    const uint64_t first_epoch = __astia_fio_aio_epoch();

    CHECK(first_epoch != 0);

    /* A cached carrier pins the ring, then the thread handle goes away. */
    CHECK(__astia_fio_ring_pin(first, first_epoch) == 0);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 1);

    /* The carrier's unpin is the last user of the old ring. */
    __astia_fio_ring_unpin(first, first_epoch);

    CHECK(g_pool->live == 0);
    CHECK(g_pool->destroys == 1);

    /* The next ring reuses the same slot address with a new epoch. */
    CHECK(test_read() == 0);

    astia_rings*   second       = g_active_ring;
    const uint64_t second_epoch = __astia_fio_aio_epoch();

    CHECK(second == first);
    CHECK(second_epoch != first_epoch);
    CHECK(g_pool->live == 1);

    /* A second, stale unpin for the old epoch must be a no-op. */
    __astia_fio_ring_unpin(first, first_epoch);

    CHECK(g_pool->live == 1);
    CHECK(g_pool->destroys == 1);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 0);
    CHECK(g_pool->destroys == 2);
}

struct destroy_argument {
    astia_rings* ring;
};

static void* destroy_ring_thread(void* argument) {
    __astia_fio_test_destroy_ring(((struct destroy_argument*) argument)->ring);

    return NULL;
}

/* Deferred CQ entries live in a thread-local signal table.  A destroy in
   another thread cannot purge this thread's table, so an entry keyed by the
   ring address alone can match a new ring that reuses the address.  The epoch
   stored with the entry must reject that match. */
static void test_signal_cq_entry_is_epoch_tagged(void) {
    reset_state();

    CHECK(test_read() == 0);

    astia_rings*   ring        = g_active_ring;
    const uint64_t first_epoch = __astia_fio_aio_epoch();

    CHECK(first_epoch != 0);

    __astia_fio_test_signal_deferred_put(ring, first_epoch, 0x1234, 77);

    struct destroy_argument argument = {ring};
    pthread_t               thread;

    CHECK(pthread_create(&thread, NULL, destroy_ring_thread, &argument) == 0);
    CHECK(pthread_join(thread, NULL) == 0);
    CHECK(g_pool->live == 0);
    CHECK(g_pool->destroys == 1);

    /* The stale handle and registry entry go away; the deferred entry in
       this thread's signal table stays.  A new ring takes the same slot. */
    __astia_fio_test_forget_tls_ring();

    CHECK(test_read() == 0);

    astia_rings*   reused       = g_active_ring;
    const uint64_t second_epoch = __astia_fio_aio_epoch();

    CHECK(reused == ring);
    CHECK(second_epoch != first_epoch);

    long result = 0;

    CHECK(__astia_fio_test_signal_deferred_take(reused, second_epoch, 0x1234, &result) ==
          0);
    CHECK(__astia_fio_test_signal_deferred_take(reused, first_epoch, 0x1234, &result) ==
          1);
    CHECK(result == 77);

    __astia_fio_prepare_exec();

    CHECK(g_pool->live == 0);
}

int main(void) {
    static struct fake_pool storage;

    g_pool = (struct fake_pool*) syscall(
        SYS_mmap, (long) 0, (long) sizeof *g_pool, (long) (PROT_READ | PROT_WRITE),
        (long) (MAP_SHARED | MAP_ANONYMOUS), (long) -1, (long) 0);

    if (g_pool == MAP_FAILED)
        g_pool = &storage;

    test_exec_tears_down_both_rings();
    test_fork_child_resets_without_touching_parent();
    test_fork_child_drops_parent_deferred_tags();
    test_aio_slot_does_not_deref_released_ring();
    test_fork_during_poll_wait_keeps_parent_ring();
    test_last_unpin_during_poll_wait_keeps_ring();
    test_stale_unpin_does_not_destroy_reused_ring();
    test_signal_cq_entry_is_epoch_tagged();
    test_repeated_exec_cycles_stay_bounded();
    test_repeated_fork_exec_cycles_stay_bounded();
    test_exit_release_is_kernel_owned();

    return fails != 0;
}
