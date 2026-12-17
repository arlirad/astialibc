#include "internal/signal_arch.h"

/* Provisional restorer: the kernel has not frozen i686's restorer contract
 * yet.  It enters the Astia SIGRETURN trap; the context layout is agreed
 * with the i686 port later. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("movl $29, %eax\n"
            "int $0x80\n"
            "hlt");
}
