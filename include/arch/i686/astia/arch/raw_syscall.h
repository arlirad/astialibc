#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap: the i686 kernel reads eax = number, ebx/ecx/edx/
 * esi/edi/ebp = a0-a5 from the saved interrupt frame, and returns the result
 * in eax (negative errno on failure).  The C ABI passes everything on the
 * stack, so the assembly shim (src/arch/i686/raw_syscall.S) loads the
 * registers. */
long __astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5);

static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    return __astia_raw6(nr, a0, a1, a2, a3, a4, a5);
}

#ifdef __cplusplus
}
#endif
