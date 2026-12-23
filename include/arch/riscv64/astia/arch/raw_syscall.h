#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap: the RISC-V syscall convention is a0..a5 with the
 * number in a7 and the return value in a0.
 *
 * The trap frame is restored wholesale on return and the syscall image only
 * rewrites a0 (result) and sepc, so only a0 is clobbered.  The trap stays out
 * of line anyway: an opaque call keeps callers from assuming anything about
 * registers the kernel might start using. */
static __attribute__((noinline, unused)) long
astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5) {
    register long x10 __asm__("a0") = a0;
    register long x11 __asm__("a1") = a1;
    register long x12 __asm__("a2") = a2;
    register long x13 __asm__("a3") = a3;
    register long x14 __asm__("a4") = a4;
    register long x15 __asm__("a5") = a5;
    register long x17 __asm__("a7") = nr;

    __asm__ volatile("ecall"
                     : "+r"(x10)
                     : "r"(x11), "r"(x12), "r"(x13), "r"(x14), "r"(x15), "r"(x17)
                     : "memory");

    return x10;
}

#ifdef __cplusplus
}
#endif
