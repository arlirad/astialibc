#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* Raw six-argument trap for the ppc32 Astia ABI (Book E / e500):
 *   r0     syscall number
 *   r3-r8  arguments a0-a5
 *   r3     result (negative errno on failure)
 *
 * The kernel restores the interrupted CR and every register outside that
 * argument/result window, so there is no CR0.SO error flag to test: callers
 * inspect the sign of the return value, exactly as <astia/api/syscalls.h>
 * documents ("negative value from <astia/api/errno.h>").
 *
 * r13 is the Astia thread pointer (TCB base, TLS image at r13 + 16) and r2
 * is the compiler TLS base (r13 + 0x7010 = TLS image start + 0x7000); the
 * kernel preserves both across the trap, so neither is scratch here.  The
 * trap lives in the assembly shim (src/arch/ppc32/raw_syscall.S) so the
 * register moves stay in one place. */
long __astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4, long a5);

static inline long astia_raw6(long nr, long a0, long a1, long a2, long a3, long a4,
                              long a5) {
    return __astia_raw6(nr, a0, a1, a2, a3, a4, a5);
}

#ifdef __cplusplus
}
#endif
