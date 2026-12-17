#pragma once

#include <stdint.h>

/* Provisional MIPS O32 signal frame, to be finalized together with the
 * kernel's MIPS port.  The kernel's syscall_return prefix comes first, then
 * the O32 state a handler must see restored: argument/result registers, the
 * interrupted pc/sp/status, callee-saved registers and the multiplied
 * lo/hi pair.  The blocked mask and the faulting pc close the record like
 * the other ports. */
typedef struct astia_mips_signal_context {
    uint32_t mode;
    uint32_t a0, a1, a2, a3;
    uint32_t v0, v1;
    uint32_t epc, sp, status;
    uint32_t s0, s1, s2, s3, s4, s5, s6, s7;
    uint32_t gp, fp, ra;
    uint32_t lo, hi;
    uint32_t blocked;
    uint32_t flags;
    uint32_t fault_epc;
} astia_mips_signal_context_t;
