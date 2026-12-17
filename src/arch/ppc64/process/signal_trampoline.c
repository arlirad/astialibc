#include "internal/signal_arch.h"

/* Provisional ppc64 contract, mirroring the other ports: the kernel enters
 * the restorer with SP = context - 8 (the slot holding this address), so the
 * sigreturn context is the word above SP.  Reconcile this with the kernel's
 * signal delivery when the ppc64 port implements it. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("addi 3, 1, 8\n"
            "li 0, 29\n"
            "sc\n"
            "trap");
}
