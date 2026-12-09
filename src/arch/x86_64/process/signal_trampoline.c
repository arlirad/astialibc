#include "internal/signal_arch.h"

__attribute__((noreturn, naked, visibility("hidden"))) void
astia_signal_trampoline(void) {
    __asm__ volatile("leaq (%rsp), %rdi\n"
                     "movl $29, %eax\n"
                     "syscall\n"
                     "ud2");
}
