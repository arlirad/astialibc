#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap.  The ppc64 syscall convention is r0 = number,
 * r3..r8 = arguments, r3 = return value.
 *
 * The return path restores r0, r2-r12, lr, ctr, xer, cr and the srr pair,
 * and r13 is reserved (the Astia thread pointer): the kernel restores it on
 * both return paths as well (astiakrn main, #1251), so it survives the trap.
 * The trap is kept out of line so callers get the ordinary C call ABI on top
 * of that. */
static __attribute__((noinline, unused)) long
astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5) {
    register long r0 __asm__("r0") = nr;
    register long r3 __asm__("r3") = a0;
    register long r4 __asm__("r4") = a1;
    register long r5 __asm__("r5") = a2;
    register long r6 __asm__("r6") = a3;
    register long r7 __asm__("r7") = a4;
    register long r8 __asm__("r8") = a5;

    __asm__ volatile("sc"
                     : "+r"(r3)
                     : "r"(r0), "r"(r4), "r"(r5), "r"(r6), "r"(r7), "r"(r8)
                     // The entry path uses r11/r12 as scratch before saving
                     // them, and ELFv2 makes r9-r12 volatile: list all four so
                     // a caller value cannot silently survive as clobbered.
                     // r13 is reserved for the thread pointer and clang
                     // rejects clobbering it; the kernel restores it on both
                     // return paths, so it needs no clobber entry (see above).
                     : "memory", "cr0", "r9", "r10", "r11", "r12", "xer", "ctr");

    return r3;
}

#ifdef __cplusplus
}
#endif
