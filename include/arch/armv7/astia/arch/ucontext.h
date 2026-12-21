#pragma once

/* The machine context is the kernel's saved user context verbatim: the
 * third argument of an ASTIA_SA_SIGINFO handler points at an
 * astia_armv7_signal_context_t.  The union below keeps that ABI as the
 * authority and adds the POSIX register names programs reach for, each
 * pinned to the kernel field it aliases.  __signal stays the complete
 * context (bookkeeping and VFP state included); the named members are only
 * the prefix that has a conventional name.
 *
 * The include is relative because this file is also compiled standalone on a
 * host of another architecture, where <astia/arch/signal_context.h> would
 * resolve to that architecture's context instead. */
#include "signal_context.h"

#include <stddef.h>
#include <stdint.h>

typedef union mcontext {
    astia_armv7_signal_context_t __signal;

    struct {
        uint32_t arm_mode;
        uint32_t arm_r0, arm_r1, arm_r2, arm_r3, arm_r4, arm_r5, arm_r6;
        uint32_t arm_pc;
        uint32_t arm_cpsr;
        uint32_t arm_sp;
        uint32_t arm_callee[7]; /* r4-r10 as preserved across the call */
        uint32_t arm_fp;        /* r11 */
        uint32_t arm_lr;        /* r14 */
        uint32_t arm_blocked;
        uint32_t arm_flags;
        uint32_t arm_fault_pc;
    };
} mcontext_t;

#if defined(__cplusplus)
#define ASTIA_ARMv7_UCONTEXT_ASSERT(condition) static_assert(condition, #condition)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define ASTIA_ARMv7_UCONTEXT_ASSERT(condition) _Static_assert(condition, #condition)
#else
#define ASTIA_ARMv7_UCONTEXT_ASSERT(condition)
#endif

ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_r0) ==
                            offsetof(astia_armv7_signal_context_t, image.r[0]));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_pc) ==
                            offsetof(astia_armv7_signal_context_t, image.pc));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_cpsr) ==
                            offsetof(astia_armv7_signal_context_t, image.cpsr));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_sp) ==
                            offsetof(astia_armv7_signal_context_t, image.sp));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_lr) ==
                            offsetof(astia_armv7_signal_context_t, image.lr));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_blocked) ==
                            offsetof(astia_armv7_signal_context_t, blocked));
ASTIA_ARMv7_UCONTEXT_ASSERT(offsetof(mcontext_t, arm_fault_pc) ==
                            offsetof(astia_armv7_signal_context_t, fault_pc));
ASTIA_ARMv7_UCONTEXT_ASSERT(sizeof(mcontext_t) == sizeof(astia_armv7_signal_context_t));

#undef ASTIA_ARMv7_UCONTEXT_ASSERT
