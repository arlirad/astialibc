#pragma once

/* Raw six-argument trap for the ppc64 Astia ABI: the number travels in r0,
 * arguments in r3-r8, the result comes back in r3 (negative errno on
 * failure) and CR0.SO reports the error.  r11 and r12 are volatile and the
 * kernel's entry delivers them back in an undefined state, so they are
 * declared clobbered. */
static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    register long r0 __asm__("r0") = nr;
    register long r3 __asm__("r3") = a0;
    register long r4 __asm__("r4") = a1;
    register long r5 __asm__("r5") = a2;
    register long r6 __asm__("r6") = a3;
    register long r7 __asm__("r7") = a4;
    register long r8 __asm__("r8") = a5;

    __asm__ volatile("sc"
                     : "+r"(r0), "+r"(r3), "+r"(r4), "+r"(r5), "+r"(r6), "+r"(r7),
                       "+r"(r8)
                     :
                     : "memory", "cr0", "r11", "r12");

    return r3;
}
