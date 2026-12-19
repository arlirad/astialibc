#include "internal/signal_arch.h"

/* The kernel enters the restorer with sp = context - 8 (the slot holding this
 * address), so the sigreturn context is the word above sp.  a7 = 29 is
 * SYS_SIGRETURN. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("addi a0, sp, 8\n"
            "li a7, 29\n"
            "ecall\n"
            "unimp");
}
