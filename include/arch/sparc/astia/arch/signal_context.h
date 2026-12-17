#pragma once

#include <stdint.h>

/* Provisional SPARC V8 signal frame, to be finalized together with the
 * kernel's SPARC port.  The kernel's syscall_return prefix comes first, then
 * the window state a handler must see restored: %g1-%g7, the %o registers,
 * the interrupted pc/npc/psr, and the callee-saved %l/%i halves of the
 * window.  The blocked mask and the faulting pc close the record like the
 * other ports. */
typedef struct astia_sparc_signal_context {
    uint32_t mode;
    uint32_t g1, g2, g3, g4, g5, g6, g7;
    uint32_t o0, o1, o2, o3, o4, o5, o7;
    uint32_t pc, npc, psr;
    uint32_t l0, l1, l2, l3, l4, l5, l6, l7;
    uint32_t i0, i1, i2, i3, i4, i5, i6, i7;
    uint32_t blocked;
    uint32_t flags;
    uint32_t fault_pc;
} astia_sparc_signal_context_t;
