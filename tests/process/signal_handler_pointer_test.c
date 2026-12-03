#include "internal/process_port.h"

#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>

static int fails;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++fails;                                                    \
        }                                                               \
    } while (0)

static uintptr_t installed_handler;
static uint32_t  installed_mask;
static uint32_t  installed_flags;
static uintptr_t installed_restorer;

long __astia_process_sigaction(int signal, const astia_sigaction_t* action,
                               astia_sigaction_t* old_action) {
    (void) signal;

    if (old_action != NULL) {
        old_action->handler  = installed_handler;
        old_action->mask     = installed_mask;
        old_action->flags    = installed_flags;
        old_action->restorer = installed_restorer;
    }

    if (action != NULL) {
        installed_handler  = action->handler;
        installed_mask     = action->mask;
        installed_flags    = action->flags;
        installed_restorer = action->restorer;
    }

    return 0;
}

long __astia_process_sigprocmask(int how, unsigned int set, unsigned int* old_set) {
    (void) how;
    (void) set;

    if (old_set != NULL)
        *old_set = 0;

    return 0;
}

long __astia_process_sigsuspend(const unsigned int* mask) {
    (void) mask;

    return -EINTR;
}

long __astia_process_sigwait(const unsigned int* set, int* signal) {
    (void) set;
    (void) signal;

    return -ENOSYS;
}

long __astia_process_sigtimedwait(const unsigned int* set, astia_siginfo_t* info,
                                  const void* timeout) {
    (void) set;
    (void) info;
    (void) timeout;

    return -ENOSYS;
}

long __astia_process_sigpending(unsigned int* set) {
    if (set != NULL)
        *set = 0;

    return 0;
}

long __astia_process_kill(int pid, int signal) {
    (void) pid;
    (void) signal;

    return 0;
}

long __astia_process_gettid(void) {
    return 1;
}

long __astia_process_thread_kill(unsigned long tid, int signal) {
    (void) tid;
    (void) signal;

    return 0;
}

/*
 * A signal handler deliberately placed at an odd address.  A one-byte
 * `ret` pad follows a 16-byte alignment boundary, so the handler label
 * that comes next lands on an odd address -- exactly what GCC 16 does at
 * -O0 when a function follows a one-byte epilogue.  The handler pointer
 * must survive the libc handler cache unchanged: no bit of a function
 * pointer is available for a calling-convention tag.
 */
#if defined(__x86_64__)
volatile int signal_pointer_test_odd_calls __attribute__((visibility("hidden")));

extern void signal_pointer_test_odd_handler(void);

__asm__(".pushsection .text\n"
        ".hidden signal_pointer_test_odd_calls\n"
        ".balign 16\n"
        ".globl signal_pointer_test_pad\n"
        "signal_pointer_test_pad:\n"
        "\tret\n"
        ".globl signal_pointer_test_odd_handler\n"
        ".type signal_pointer_test_odd_handler, @function\n"
        "signal_pointer_test_odd_handler:\n"
        "\tmovl $1, signal_pointer_test_odd_calls(%rip)\n"
        "\tret\n"
        ".size signal_pointer_test_odd_handler, .-signal_pointer_test_odd_handler\n"
        ".popsection\n");
#endif

typedef void (*signal_test_three_arg_handler)(int, siginfo_t*, void*);

#if defined(__x86_64__)
/*
 * GCC folds `(uintptr_t) function & 1` to zero because it assumes function
 * addresses are aligned, so read the pointer back through a noinline
 * boundary before inspecting its low bit.
 */
static __attribute__((noinline)) uintptr_t signal_pointer_test_odd_address(void) {
    return (uintptr_t) signal_pointer_test_odd_handler;
}

static void deliver_plain(void) {
    ((signal_test_three_arg_handler) installed_handler)(SIGUSR1, NULL, NULL);
}

static void deliver_siginfo(void) {
    siginfo_t info = {0};

    ((signal_test_three_arg_handler) installed_handler)(SIGUSR1, &info, NULL);
}

static void test_odd_plain_handler_survives_the_cache(void) {
    struct sigaction action = {0};
    struct sigaction old    = {0};

    CHECK((signal_pointer_test_odd_address() & 1u) == 1u);

    signal_pointer_test_odd_calls = 0;
    action.sa_handler             = (sighandler_t) signal_pointer_test_odd_handler;
    action.sa_flags               = 0;

    CHECK(sigemptyset(&action.sa_mask) == 0);
    CHECK(sigaction(SIGUSR1, &action, NULL) == 0);
    CHECK(installed_flags == 0);
    CHECK(installed_mask == 0);
    CHECK(installed_restorer != 0);
    CHECK(installed_handler != (uintptr_t) signal_pointer_test_odd_handler);

    deliver_plain();
    CHECK(signal_pointer_test_odd_calls == 1);

    CHECK(sigaction(SIGUSR1, NULL, &old) == 0);
    CHECK((uintptr_t) old.sa_handler == (uintptr_t) signal_pointer_test_odd_handler);
}

static void test_odd_siginfo_handler_survives_the_cache(void) {
    struct sigaction action = {0};
    struct sigaction old    = {0};

    signal_pointer_test_odd_calls = 0;
    action.sa_sigaction           = (sigaction_handler_t) signal_pointer_test_odd_handler;
    action.sa_flags               = SA_SIGINFO;

    CHECK(sigemptyset(&action.sa_mask) == 0);
    CHECK(sigaction(SIGUSR1, &action, NULL) == 0);
    CHECK(installed_flags == SA_SIGINFO);
    CHECK(installed_mask == 0);
    CHECK(installed_restorer != 0);
    CHECK(installed_handler != (uintptr_t) signal_pointer_test_odd_handler);

    deliver_siginfo();
    CHECK(signal_pointer_test_odd_calls == 1);

    CHECK(sigaction(SIGUSR1, NULL, &old) == 0);
    CHECK((uintptr_t) old.sa_sigaction == (uintptr_t) signal_pointer_test_odd_handler);
    CHECK(old.sa_flags == SA_SIGINFO);
}

int main(void) {
    test_odd_plain_handler_survives_the_cache();
    test_odd_siginfo_handler_survives_the_cache();

    return fails != 0;
}
#else
int main(void) {
    printf("SKIP %s: odd-address handler fixture is x86_64-only\n", __FILE__);

    return 0;
}
#endif
