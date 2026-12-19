/* The ARMv7 signal frame is part of the kernel ABI.  Pin its size and every
 * field offset to the layout in the kernel's
 * include/arch/armv7/astia/arch/signal_context.h so a drift on either side
 * fails the build instead of corrupting a handler's return context.
 *
 * The include is path-qualified because a host test build targets another
 * architecture and would otherwise pick that architecture's context. */
#include <arch/armv7/astia/arch/signal_context.h>

#include <stddef.h>

_Static_assert(sizeof(astia_armv7_syscall_image_t) == 80,
               "ARMv7 syscall image size must match the kernel ABI");
_Static_assert(sizeof(astia_armv7_signal_context_t) == 352,
               "ARMv7 signal context size must match the kernel ABI");

_Static_assert(offsetof(astia_armv7_syscall_image_t, mode) == 0, "mode offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, r) == 4, "r0 offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, r[6]) == 28, "r6 offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, pc) == 32, "pc offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, cpsr) == 36, "cpsr offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, sp) == 40, "sp offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, callee) == 44, "r4 offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, callee[6]) == 68, "r10 offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, fp) == 72, "r11 offset");
_Static_assert(offsetof(astia_armv7_syscall_image_t, lr) == 76, "lr offset");

_Static_assert(offsetof(astia_armv7_signal_context_t, image) == 0, "image offset");
_Static_assert(offsetof(astia_armv7_signal_context_t, blocked) == 80, "blocked offset");
_Static_assert(offsetof(astia_armv7_signal_context_t, flags) == 84, "flags offset");
_Static_assert(offsetof(astia_armv7_signal_context_t, fault_pc) == 88, "fault_pc offset");

/* The restorer locates the context at [sp + 8]; keep the documented slot in
 * step with the trampoline's "add r0, sp, #8". */
_Static_assert(ASTIA_SIGNAL_CONTEXT_STACK_OFFSET == 8,
               "restorer context slot must be 8 bytes above sp");

int main(void) {
    return 0;
}
