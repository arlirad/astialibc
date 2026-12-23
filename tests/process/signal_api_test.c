#include "internal/process_port.h"
#include "support/check.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>

static int              observed_signal;
static struct sigaction observed_action;
static int              observed_how;
static sigset_t         observed_set;
static sigset_t         suspend_mask;
static astia_sigset_t   pending_result;

long __astia_process_sigaction(int signal, const astia_sigaction_t* action,
                               astia_sigaction_t* old_action) {
    observed_signal = signal;

    if (action != NULL)
        observed_action = *(const struct sigaction*) action;

    if (old_action != NULL) {
        *old_action = (astia_sigaction_t){0};

        old_action->mask.rt_mask = 1u << (SIGRTMAX - SIGRTMIN);
    }

    return 0;
}

long __astia_process_sigprocmask(int how, const astia_sigset_t* set,
                                 astia_sigset_t* old_set) {
    observed_how = how;

    if (set != NULL) {
        observed_set.mask    = set->mask;
        observed_set.rt_mask = set->rt_mask;
    }

    if (old_set != NULL) {
        old_set->mask    = (1u << SIGUSR1) | (1u << SIGTERM);
        old_set->rt_mask = 0;
    }

    return 0;
}

long __astia_process_sigsuspend(const astia_sigset_t* mask) {
    suspend_mask.mask    = mask->mask;
    suspend_mask.rt_mask = mask->rt_mask;

    return -EINTR;
}

long __astia_process_sigpending(astia_sigset_t* set) {
    *set = pending_result;

    return 0;
}

int main(void) {
    sigset_t         old;
    sigset_t         set;
    struct sigaction restart_action = {0};

    CHECK(sigignore(SIGUSR1) == 0);
    CHECK(observed_signal == SIGUSR1);
    CHECK(observed_action.sa_handler == SIG_IGN);

    restart_action.sa_handler = SIG_DFL;
    restart_action.sa_flags   = SA_RESTART;

    CHECK(sigemptyset(&restart_action.sa_mask) == 0);
    CHECK(sigaction(SIGUSR1, &restart_action, NULL) == 0);
    CHECK(observed_action.sa_flags == SA_RESTART);

    restart_action.sa_flags = SA_NODEFER | SA_RESETHAND;

    CHECK(sigaction(SIGUSR1, &restart_action, NULL) == 0);
    CHECK(observed_action.sa_flags == (SA_NODEFER | SA_RESETHAND));

    CHECK(sigaddset(&restart_action.sa_mask, SIGRTMIN) == 0);
    CHECK(sigaction(SIGUSR1, &restart_action, NULL) == 0);
    CHECK(sigismember(&observed_action.sa_mask, SIGRTMIN) == 1);

    struct sigaction previous = {0};

    CHECK(sigaction(SIGUSR1, NULL, &previous) == 0);
    CHECK(sigismember(&previous.sa_mask, SIGRTMAX) == 1);
    CHECK(sigismember(&previous.sa_mask, SIGRTMIN) == 0);

    CHECK(sigprocmask(SIG_SETMASK, NULL, &old) == 0);
    CHECK(observed_how == SIG_BLOCK);
    CHECK(observed_set.mask == 0 && observed_set.rt_mask == 0);
    CHECK(sigismember(&old, SIGUSR1) == 1);
    CHECK(sigismember(&old, SIGTERM) == 1);
    CHECK(sigismember(&old, SIGRTMIN) == 0);

    CHECK(sighold(SIGUSR1) == 0);
    CHECK(observed_how == SIG_BLOCK);
    CHECK(sigismember(&observed_set, SIGUSR1) == 1);
    CHECK(sigrelse(SIGUSR1) == 0);
    CHECK(observed_how == SIG_UNBLOCK);
    CHECK(sigismember(&observed_set, SIGUSR1) == 1);

    errno = 0;

    CHECK(sighold(0) == -1 && errno == EINVAL);

    errno = 0;

    CHECK(sigrelse(NSIG) == -1 && errno == EINVAL);

    CHECK(SIGAIO == 16);
    CHECK(SIGIO == 29);
    CHECK(SIGPOLL == SIGIO);
    CHECK(NSIG == 65);
    CHECK(SIGRTMIN == 34);
    CHECK(SIGRTMAX == 64);

    CHECK(sigaction(SIGAIO, &restart_action, NULL) == 0);
    CHECK(observed_signal == SIGAIO);
    CHECK(sighold(SIGAIO) == 0);
    CHECK(observed_how == SIG_BLOCK);
    CHECK(sigismember(&observed_set, SIGAIO) == 1);
    CHECK(sigrelse(SIGAIO) == 0);
    CHECK(observed_how == SIG_UNBLOCK);
    CHECK(sigismember(&observed_set, SIGAIO) == 1);

    CHECK(sigemptyset(&set) == 0);
    CHECK(sigaddset(&set, SIGRTMIN) == 0);
    CHECK(sigismember(&set, SIGRTMIN) == 1);
    CHECK(sigaddset(&set, SIGRTMAX) == 0);
    CHECK(sigismember(&set, SIGRTMAX) == 1);
    CHECK(sigdelset(&set, SIGRTMIN) == 0);
    CHECK(sigismember(&set, SIGRTMIN) == 0);

    errno = 0;

    CHECK(sigaddset(&set, 32) == -1 && errno == EINVAL);

    errno = 0;

    CHECK(sigaddset(&set, 33) == -1 && errno == EINVAL);

    errno = 0;

    CHECK(sigdelset(&set, NSIG) == -1 && errno == EINVAL);

    CHECK(sigfillset(&set) == 0);
    CHECK(sigismember(&set, SIGUSR1) == 1);
    CHECK(sigismember(&set, SIGRTMIN) == 1);
    CHECK(sigismember(&set, SIGRTMAX) == 1);

    CHECK(sighold(SIGRTMIN) == 0);
    CHECK(observed_how == SIG_BLOCK);
    CHECK(sigismember(&observed_set, SIGRTMIN) == 1);
    CHECK(sigrelse(SIGRTMIN) == 0);
    CHECK(observed_how == SIG_UNBLOCK);
    CHECK(sigismember(&observed_set, SIGRTMIN) == 1);

    errno = 0;

    CHECK(sigpause(SIGUSR1) == -1 && errno == EINTR);
    CHECK(sigismember(&suspend_mask, SIGUSR1) == 0);
    CHECK(sigismember(&suspend_mask, SIGTERM) != 0);

    pending_result.mask    = 1u << SIGTERM;
    pending_result.rt_mask = 1u << (SIGRTMAX - SIGRTMIN);

    CHECK(sigpending(&set) == 0);
    CHECK(sigismember(&set, SIGTERM) == 1);
    CHECK(sigismember(&set, SIGRTMAX) == 1);
    CHECK(sigismember(&set, SIGRTMIN) == 0);

    return fails != 0;
}
