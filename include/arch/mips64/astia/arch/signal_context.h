#pragma once

#include <stdint.h>

/* Provisional MIPS N64 signal frame, to be finalized together with a
 * kernel MIPS64 port.  Mirror of the O32 shape: the kernel's syscall_return
 * prefix comes first (mode marker), then the N64 state a handler must see
 * restored - argument/result registers (a0-a5 are all register-passed on
 * N64), the interrupted pc/sp/status, callee-saved registers, the
 * multiplied lo/hi pair, the blocked mask and the faulting pc.  gp and v1 are
 * deliberately absent: N64 does not treat gp as callee-saved and the Astia
 * syscall result is a single $2 value.  No MIPS64 kernel contract exists
 * yet; reconcile this with the kernel port when it lands. */
typedef struct astia_mips64_signal_context {
    uint64_t mode;
    uint64_t a0, a1, a2, a3, a4, a5;
    uint64_t v0;
    uint64_t epc, sp, status;
    uint64_t s0, s1, s2, s3, s4, s5, s6, s7;
    uint64_t fp, ra;
    uint64_t lo, hi;
    uint64_t blocked;
    uint64_t flags;
    uint64_t fault_epc;
} astia_mips64_signal_context_t;
