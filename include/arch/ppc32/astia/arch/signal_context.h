#pragma once

#include <stdint.h>

/* ppc32 signal frame, mirroring the kernel ABI
 * (kernel/include/arch/ppc/astia/arch/signal_context.h): the 39-word
 * syscall_return prefix comes first (mode marker, r3-r8, SRR0/SRR1, SP,
 * r14-r31, LR, CR, r13/TP, then r0, r2, r9-r12, XER, CTR), followed by the
 * signal bookkeeping the fault path adds.  restore_signal copies the whole
 * prefix, so every image word must stay contiguous in front of `blocked`.
 * Keep the two definitions in lockstep.
 *
 * Restorer contract (ppc32 SysV):
 *   handler entry:  SP = context - 16, [SP + 8] = restorer,
 *                   [SP + 16] = context; r3 = signo, r4 = info,
 *                   r5 = context, LR = restorer.
 *   restorer entry: the handler returns through LR with SP unchanged, so
 *                   the context is at [SP + 16].  r5 is caller-saved and a
 *                   handler may clobber it, so the libc trampoline derives
 *                   the SYS_SIGRETURN argument from SP instead.
 *
 * The fault image leaves the r14-r31 words zero: the exception vector only
 * saves the volatile set and a fault context is deliberately non-resumable
 * (sigreturn on it terminates with SIGSEGV).  A syscall-exit image is
 * complete and can be resumed. */
typedef struct astia_ppc32_signal_context {
    uint32_t mode;
    uint32_t gpr[6]; /* r3-r8 */
    uint32_t srr0;
    uint32_t srr1;
    uint32_t sp;
    uint32_t callee[18]; /* r14-r31 */
    uint32_t lr;
    uint32_t cr;
    uint32_t tp; /* r13, the Astia thread pointer */
    uint32_t r0;
    uint32_t r2; /* compiler TLS base, r13 + 0x7010 */
    uint32_t r9;
    uint32_t r10;
    uint32_t r11;
    uint32_t r12;
    uint32_t xer;
    uint32_t ctr;
    uint32_t blocked;
    uint32_t flags;
    uint32_t fault_srr0;
} astia_ppc32_signal_context_t;

/* Offset from the restorer's stack pointer to the saved context.  The
 * kernel's ppc entry-stack policy enters the handler 16 bytes below the
 * context; the slot at +8 holds the restorer address. */
#define ASTIA_SIGNAL_CONTEXT_STACK_OFFSET 16
