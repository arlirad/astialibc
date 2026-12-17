#pragma once

#include <stdint.h>

/* Provisional ppc64 signal frame.  The kernel's syscall_return prefix comes
 * first (mode marker), then the ELFv2 state a handler must see restored:
 * argument/result registers (r3-r10 are the ABI argument registers), the
 * interrupted nip/msr/r1, callee-saved GPRs, CR, LR/CTR, the blocked mask and
 * the faulting address.  r2 (TOC) and r13 (thread pointer) are included
 * because ELFv2 makes them non-volatile.  Reconcile this with the kernel
 * signal delivery when the ppc64 port implements it. */
typedef struct astia_ppc64_signal_context {
    uint64_t mode;
    uint64_t r3, r4, r5, r6, r7, r8, r9, r10;
    uint64_t r3_result;
    uint64_t nip, msr, sp;
    uint64_t r14, r15, r16, r17, r18, r19, r20, r21;
    uint64_t r22, r23, r24, r25, r26, r27, r28, r29;
    uint64_t r30, r31;
    uint64_t cr, lr, ctr, xer;
    uint64_t r0, r2, r13;
    uint64_t blocked;
    uint64_t flags;
    uint64_t fault_addr;
} astia_ppc64_signal_context_t;
