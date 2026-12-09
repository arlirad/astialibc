#include "internal/signal_arch.h"

/* The kernel enters the restorer with SP = context - 8 (the slot holding this
 * address), so the sigreturn context is the word above SP. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("add x0, sp, #8\n"
            "mov x8, #29\n"
            "svc #0\n"
            "brk #0");
}
