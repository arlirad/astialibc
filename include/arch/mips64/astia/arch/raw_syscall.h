#pragma once

/* Raw six-argument trap: MIPS N64 passes integer arguments in $4-$11, so
 * with six arguments and the number everything fits in registers - no stack
 * marshalling, unlike O32.  The number travels in $2 and the result comes
 * back there (negative errno on failure); $3 carries nothing. */
static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    register long v0 __asm__("$2") = nr;
    register long r4 __asm__("$4") = a0;
    register long r5 __asm__("$5") = a1;
    register long r6 __asm__("$6") = a2;
    register long r7 __asm__("$7") = a3;
    register long r8 __asm__("$8") = a4;
    register long r9 __asm__("$9") = a5;

    __asm__ volatile("syscall"
                     : "+r"(v0), "+r"(r4), "+r"(r5), "+r"(r6), "+r"(r7), "+r"(r8),
                       "+r"(r9)
                     :
                     : "memory");

    return v0;
}
