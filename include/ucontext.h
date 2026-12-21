#pragma once

/* POSIX <ucontext.h>.  The context types live in <sys/ucontext.h>.
 *
 * The getcontext()/setcontext()/swapcontext()/makecontext() family is not
 * provided: the signal-handler context the kernel delivers is the only user
 * context Astia defines, and setjmp()/longjmp() cover in-process switching. */
#include <sys/ucontext.h>
