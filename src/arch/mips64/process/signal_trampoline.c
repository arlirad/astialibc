#include "internal/signal_arch.h"

/* Provisional kernel contract, mirroring the other ports: the kernel enters
 * the restorer with SP = context - 8 (the slot holding this address), so the
 * sigreturn context is the word above SP.  The MIPS64 port finalizes this
 * together with its signal delivery. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("daddiu $4, $29, 8\n"
            "li $2, 29\n"
            "syscall\n"
            "break 0");
}
