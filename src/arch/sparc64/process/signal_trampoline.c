#include "internal/signal_arch.h"

/* Provisional restorer contract, mirroring the V8 port: the kernel enters
 * it with SP pointing at the signal context, which is handed to sigreturn in
 * %o0.  The final SPARC64 layout (saved pc/npc/pstate, register window
 * image) is agreed with the kernel port; this does not assume another
 * architecture's frame. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("mov %sp, %o0\n"
            "mov 29, %g1\n"
            "ta 0x6d\n"
            "nop");
}
