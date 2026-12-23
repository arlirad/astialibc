#include "internal/process_port.h"
#include "support/check.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>

static int            calls;
static astia_sigset_t observed_set;

long __astia_process_sigwait(const astia_sigset_t* set, int* signal) {
    ++calls;

    observed_set = *set;
    *signal      = SIGUSR1;

    return 0;
}

long __astia_process_sigsuspend(const astia_sigset_t* mask) {
    (void) mask;

    return 0;
}

int main(void) {
    sigset_t set;

    int signal = 0;

    CHECK(sigemptyset(&set) == 0);
    CHECK(sigaddset(&set, SIGUSR1) == 0);
    CHECK(sigaddset(&set, SIGRTMIN) == 0);
    CHECK(sigwait(&set, &signal) == 0);
    CHECK(calls == 1);
    CHECK(observed_set.mask == set.mask && observed_set.rt_mask == set.rt_mask);
    CHECK(signal == SIGUSR1);

    return fails != 0;
}
