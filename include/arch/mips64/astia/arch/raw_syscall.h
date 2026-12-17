#pragma once

/* Raw six-argument trap: MIPS N64 passes integer arguments in $4-$11, so
 * the number travels in $2 and a0-a5 in $4-$9 - no stack marshalling is
 * needed, unlike O32.  The shim in src/arch/mips64/raw_syscall.S performs
 * the register shift. */
long __astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5);

static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    return __astia_raw6(nr, a0, a1, a2, a3, a4, a5);
}
