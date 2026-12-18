#include "internal/signal_arch.h"

/* The kernel enters a ppc32 signal handler with SP = context - 16: the slot
   at SP + 8 holds this restorer's address and the saved context starts at
   SP + 16 (the ppc entry-stack policy in the kernel's syscall image).  r5
   holds the context on handler entry, but it is caller-saved and a handler
   may clobber it, so the restorer derives the SYS_SIGRETURN argument from SP
   instead.  SYS_SIGRETURN is 29 in the shared syscall table; ppc32 passes
   the number in r0 and the context in r3. */
__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__("addi 3, 1, 16\n"
            "li 0, 29\n"
            "sc\n"
            "trap");
}
