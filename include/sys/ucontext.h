#pragma once

/* POSIX user context.
 *
 * A SA_SIGINFO handler receives the kernel's saved user context as its third
 * argument.  mcontext_t (from the selected port's <astia/arch/ucontext.h>)
 * overlays that frame, so uc_mcontext is the first member: a handler can read
 * or rewrite the registers that sigreturn will install.
 *
 * uc_link, uc_stack and uc_sigmask describe contexts created by getcontext().
 * Astia does not provide that family, and in a signal handler they lie past
 * the end of the delivered frame, so only uc_mcontext is valid there. */

#include <astia/arch/ucontext.h>

#include <signal.h>

typedef struct ucontext_t {
    mcontext_t         uc_mcontext;
    struct ucontext_t* uc_link;
    stack_t            uc_stack;
    sigset_t           uc_sigmask;
} ucontext_t;
