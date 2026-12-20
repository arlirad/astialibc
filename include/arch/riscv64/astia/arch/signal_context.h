#pragma once

#include <stddef.h>
#include <stdint.h>

/* Matches the kernel's 25-word syscall_return prefix plus the RISC-V signal
 * bookkeeping (same shape as the kernel's riscv64 signal context). */
typedef struct astia_riscv64_signal_context {
    uint64_t mode;
    uint64_t a0, a1, a2, a3, a4, a5;
    uint64_t sepc, sstatus, sp;
    uint64_t s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
    uint64_t ra;
    uint64_t tp;
    uint64_t gp;
    uint64_t t[7];
    uint64_t f[32];
    uint64_t fcsr;
    uint64_t blocked;
    uint64_t flags;
    uint64_t fault_sepc;
} astia_riscv64_signal_context_t;

#if defined(__cplusplus)
#define ASTIA_RISCV64_SIGNAL_ASSERT(condition, message) static_assert(condition, message)
#else
#define ASTIA_RISCV64_SIGNAL_ASSERT(condition, message) _Static_assert(condition, message)
#endif

ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, gp) == 192,
                            "signal gp ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, t) == 200,
                            "signal t0-t6 ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, f) == 256,
                            "signal FP register ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, fcsr) == 512,
                            "signal fcsr ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, blocked) == 520,
                            "signal blocked ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, flags) == 528,
                            "signal flags ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(offsetof(astia_riscv64_signal_context_t, fault_sepc) == 536,
                            "signal fault_sepc ABI offset");
ASTIA_RISCV64_SIGNAL_ASSERT(sizeof(astia_riscv64_signal_context_t) == 544,
                            "signal context ABI size");

#undef ASTIA_RISCV64_SIGNAL_ASSERT
