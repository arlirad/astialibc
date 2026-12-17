#include "internal/signal_arch.h"

/* Provisional restorer contract from the ARMv7 port: the kernel enters the
 * restorer with LR set and the handler frame holding r0 = signo, r1 = info,
 * r2 = context.  Hand the context to sigreturn.
 *
 * TODO: the exact Astia SIGRETURN trap number comes from the kernel port;
 * SYS_SIGRETURN is 29 in the shared syscall table. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("mov r0, r2\n"
            "mov r7, #29\n"
            "svc 0\n"
            "udf #0");
}
