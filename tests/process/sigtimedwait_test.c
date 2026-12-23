#include "internal/process_port.h"
#include "support/check.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <time.h>

static int                    calls;
static const astia_sigset_t*  observed_set;
static astia_siginfo_t*       observed_info;
static const struct timespec* observed_timeout;
static long                   result;

long __astia_process_sigtimedwait(const astia_sigset_t* set, astia_siginfo_t* info,
                                  const void* timeout) {
    ++calls;

    observed_set     = set;
    observed_info    = info;
    observed_timeout = (const struct timespec*) timeout;

    if (info != NULL) {
        info->signo           = SIGUSR1;
        info->errno_value     = 7;
        info->code            = SI_QUEUE;
        info->pid             = 9;
        info->uid             = 10;
        info->status          = 11;
        info->value.sival_int = 0x2468;
    }

    return result;
}

int main(void) {
    sigset_t        set;
    siginfo_t       info    = {0};
    struct timespec timeout = {2, 3};

    CHECK(sigemptyset(&set) == 0);
    CHECK(sigaddset(&set, SIGUSR1) == 0);

    result = SIGUSR1;

    CHECK(sigtimedwait(&set, &info, &timeout) == SIGUSR1);
    CHECK(calls == 1);
    CHECK(observed_set != NULL);
    CHECK(observed_set->mask == set.mask && observed_set->rt_mask == set.rt_mask);
    CHECK(observed_info != NULL);
    CHECK(observed_timeout != NULL);
    CHECK(observed_timeout->tv_sec == timeout.tv_sec);
    CHECK(observed_timeout->tv_nsec == timeout.tv_nsec);
    CHECK(info.si_signo == SIGUSR1 && info.si_errno == 7 && info.si_code == SI_QUEUE &&
          info.si_pid == 9 && info.si_uid == 10 && info.si_status == 11);
    CHECK(info.si_value.sival_int == 0x2468);

    CHECK(sigaddset(&set, SIGRTMIN) == 0);

    result = SIGRTMIN;

    CHECK(sigwaitinfo(&set, &info) == SIGRTMIN);
    CHECK(calls == 2);
    CHECK(observed_set != NULL);
    CHECK(observed_set->mask == set.mask && observed_set->rt_mask == set.rt_mask);
    CHECK(observed_info != NULL);
    CHECK(observed_timeout == NULL);
    CHECK(info.si_signo == SIGUSR1 && info.si_errno == 7 && info.si_code == SI_QUEUE &&
          info.si_pid == 9 && info.si_uid == 10 && info.si_status == 11);
    CHECK(info.si_value.sival_int == 0x2468);

    result = -EAGAIN;
    errno  = 0;

    CHECK(sigwaitinfo(&set, NULL) == -1);
    CHECK(errno == EAGAIN);
    CHECK(calls == 3);
    CHECK(observed_info == NULL);
    CHECK(observed_timeout == NULL);

    errno = 0;

    CHECK(sigtimedwait(&set, NULL, NULL) == -1);
    CHECK(errno == EAGAIN);
    CHECK(calls == 4);
    CHECK(observed_info == NULL);
    CHECK(observed_timeout == NULL);

    return fails != 0;
}
