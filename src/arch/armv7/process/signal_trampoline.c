#include "internal/signal_arch.h"

/* The kernel enters the restorer with sp = context - 8: [sp] holds this
 * restorer's address and [sp + 8] the ucontext
 * (ASTIA_SIGNAL_CONTEXT_STACK_OFFSET in <astia/arch/signal_context.h>).
 * r2 also holds the context on handler entry, but it is caller-saved and a
 * handler may clobber it, so derive the argument from the stack instead.
 *
 * SYS_SIGRETURN is 29 in the shared syscall table; ARMv7 passes the number
 * in r7. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("add r0, sp, #8\n"
            "mov r7, #29\n"
            "svc 0\n"
            "udf #0");
}
