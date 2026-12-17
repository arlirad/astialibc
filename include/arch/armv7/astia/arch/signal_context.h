#pragma once

#include <stdint.h>

/* Provisional ARMv7 signal frame, to be finalized together with the
 * kernel's ARMv7 port.  The kernel's syscall_return prefix comes first,
 * then the core register state a handler must see restored (r0-r3, r12,
 * lr, sp, pc, cpsr) and the callee-saved r4-r11.  The blocked mask and the
 * faulting pc close the record like the other ports. */
typedef struct astia_armv7_signal_context {
    uint32_t mode;
    uint32_t r0, r1, r2, r3, r12;
    uint32_t lr, sp, pc, cpsr;
    uint32_t r4, r5, r6, r7, r8, r9, r10, r11;
    uint32_t blocked;
    uint32_t flags;
    uint32_t fault_pc;
} astia_armv7_signal_context_t;
