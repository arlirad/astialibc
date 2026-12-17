#pragma once

#include <stdint.h>

/* Provisional SPARC V9 signal frame, mirroring the 32-bit SPARC header with
 * LP64 fields and the same field order: the kernel's syscall_return prefix
 * comes first, then the window state a handler must see restored - %g1-%g7,
 * the %o registers, the interrupted pc/npc, the callee-saved %l/%i halves of
 * the window, the blocked mask and the faulting pc.  V9 has %pstate where V8
 * has %psr; the saved %sp is stored raw (V9 stack bias included) and must not
 * be dereferenced.  The sparc64 kernel has no signal implementation yet, so
 * this is provisional exactly like the V8 one: finalize with that port. */
typedef struct astia_sparc64_signal_context {
    uint64_t mode;
    uint64_t g1, g2, g3, g4, g5, g6, g7;
    uint64_t o0, o1, o2, o3, o4, o5, o7;
    uint64_t pc, npc, pstate;
    uint64_t l0, l1, l2, l3, l4, l5, l6, l7;
    uint64_t i0, i1, i2, i3, i4, i5, i6, i7;
    uint64_t blocked;
    uint64_t flags;
    uint64_t fault_pc;
} astia_sparc64_signal_context_t;
