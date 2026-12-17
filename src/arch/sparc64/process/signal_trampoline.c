#include "internal/signal_arch.h"

/* Provisional restorer contract, matching the sun4u port: the handler
 * returns through %i7 + 8 into this trampoline, which hands the signal
 * context at SP to sigreturn in %o0.  The final SPARC64 layout (saved
 * pc/npc/tstate, register window image) is agreed with the kernel port. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("mov %sp, %o0\n"
            "mov 29, %g1\n"
            "ta 0x6d\n"
            "nop");
}
