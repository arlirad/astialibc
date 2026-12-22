#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap: MIPS O32 passes the first four arguments in
 * $4-$7 and the rest in the stack argument slots, with the number in $2.
 * The stack marshalling lives in the assembly shim
 * (src/arch/mips/raw_syscall.S), which every wrapper calls. */
long __astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5);

static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    return __astia_raw6(nr, a0, a1, a2, a3, a4, a5);
}

#ifdef __cplusplus
}
#endif
