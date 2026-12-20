/* mcontext_t is the POSIX view of the kernel's ARMv7 signal frame.  Pin the
 * register names to the kernel offsets in
 * include/arch/armv7/astia/arch/signal_context.h so a drift on either side
 * fails the build instead of making a handler read the wrong register.
 *
 * The include is path-qualified because a host test build targets another
 * architecture and would otherwise pick that architecture's context. */
#include <arch/armv7/astia/arch/ucontext.h>

#include <stddef.h>

_Static_assert(offsetof(mcontext_t, arm_r0) == 4, "arm_r0 must alias image.r[0]");
_Static_assert(offsetof(mcontext_t, arm_pc) == 32, "arm_pc must alias image.pc");
_Static_assert(offsetof(mcontext_t, arm_cpsr) == 36, "arm_cpsr must alias image.cpsr");
_Static_assert(offsetof(mcontext_t, arm_sp) == 40, "arm_sp must alias image.sp");
_Static_assert(offsetof(mcontext_t, arm_fp) == 72, "arm_fp must alias image.fp");
_Static_assert(offsetof(mcontext_t, arm_lr) == 76, "arm_lr must alias image.lr");
_Static_assert(offsetof(mcontext_t, arm_blocked) == 80, "arm_blocked must alias blocked");
_Static_assert(offsetof(mcontext_t, arm_flags) == 84, "arm_flags must alias flags");
_Static_assert(offsetof(mcontext_t, arm_fault_pc) == 88,
               "arm_fault_pc must alias fault_pc");
_Static_assert(sizeof(mcontext_t) == 352,
               "mcontext_t must cover the whole signal context");

int main(void) {
    return 0;
}
