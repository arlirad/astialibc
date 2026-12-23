#include "internal/process_port.h"
#include "support/check.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>

static int            calls;
static int            observed_pid;
static int            observed_signal;
static astia_sigval_t observed_value;
static long           result;

long __astia_process_sigqueue(int pid, int signal, astia_sigval_t value) {
    ++calls;

    observed_pid    = pid;
    observed_signal = signal;
    observed_value  = value;

    return result;
}

int main(void) {
    union sigval value;

    value.sival_ptr = (void*) 0x1234;

    result = 0;

    CHECK(sigqueue(123, SIGUSR1, value) == 0);
    CHECK(calls == 1);
    CHECK(observed_pid == 123);
    CHECK(observed_signal == SIGUSR1);
    CHECK(observed_value.sival_ptr == (uintptr_t) 0x1234);

    value.sival_int = 0x5678;
    result          = 0;

    CHECK(sigqueue(-7, SIGRTMIN, value) == 0);
    CHECK(calls == 2);
    CHECK(observed_pid == -7);
    CHECK(observed_signal == SIGRTMIN);
    CHECK(observed_value.sival_int == 0x5678);

    result = -EAGAIN;
    errno  = 0;

    CHECK(sigqueue(1, SIGUSR2, value) == -1);
    CHECK(errno == EAGAIN);
    CHECK(calls == 3);

    result = -EINVAL;
    errno  = 0;

    CHECK(sigqueue(1, 0, value) == -1);
    CHECK(errno == EINVAL);
    CHECK(calls == 4);

    return fails != 0;
}
