/* Pin the RISC-V64 signal frame layout mirrored by astiakrn. */
#include <arch/riscv64/astia/arch/signal_context.h>

_Static_assert(offsetof(astia_riscv64_signal_context_t, mode) == 0, "mode offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, a[0]) == 8, "a0 offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, sepc) == 56, "sepc offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, callee[0]) == 80, "s0 offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, ra) == 176, "ra offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, gp) == 192, "gp offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, t) == 200, "t0-t6 offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, f) == 256, "f offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, fcsr) == 512, "fcsr offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, blocked) == 520,
               "blocked offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, flags) == 528, "flags offset");
_Static_assert(offsetof(astia_riscv64_signal_context_t, fault_sepc) == 536,
               "fault sepc offset");
_Static_assert(sizeof(astia_riscv64_signal_context_t) == 544, "context size");

int main(void) {
    return 0;
}
