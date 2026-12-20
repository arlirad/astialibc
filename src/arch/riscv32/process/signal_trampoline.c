#include "internal/signal_arch.h"

/* The kernel enters the restorer with sp = context - 8: [sp] holds this
 * restorer's address and [sp + 8] the sigreturn context.  The restorer slot
 * is an 8-byte field on every Astia port (aarch64, mips and riscv64 read
 * sp + 8 from the same contract), so a 32-bit port must not shrink it to
 * XLEN.  a7 = 29 is SYS_SIGRETURN. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("addi a0, sp, 8\n"
            "li a7, 29\n"
            "ecall\n"
            "unimp");
}
