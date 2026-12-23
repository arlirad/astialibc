#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap: the x86_64 syscall convention is
 * (rdi, rsi, rdx, r10, r8, r9) with the number in rax.
 *
 * The trap is opaque on purpose.  The kernel's return path restores only the
 * callee-saved registers (rbx, rbp, r12-r15), rsp, rflags and rip: rdi, rsi,
 * rdx, r8, r9, r10, rcx and r11 come back as the kernel left them, and rdi,
 * rsi, rdx, r8, r9, r10 are also the argument registers, so they cannot be
 * listed as clobbers.  Keeping the trap out of line makes every caller treat
 * them as clobbered by the ordinary C call ABI. */
static __attribute__((noinline, unused)) long
astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5) {
    register long r10 __asm__("r10") = a3;
    register long r8 __asm__("r8")   = a4;
    register long r9 __asm__("r9")   = a5;
    long          ret;

    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(nr), "D"(a0), "S"(a1), "d"(a2), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory");

    return ret;
}

#ifdef __cplusplus
}
#endif
