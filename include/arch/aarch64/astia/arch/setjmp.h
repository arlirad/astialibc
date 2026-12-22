#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* AAPCS64 callee-saved state: x19-x28, x29, x30, sp and the longjmp value.
 * The compiler has no __builtin_setjmp for AArch64, so the port owns the
 * primitive (src/arch/aarch64/process/setjmp.c). */
typedef unsigned long jmp_buf[16];

#define __ASTIA_JMP_BUF_VALUE_SLOT 15

int __astia_setjmp_aarch64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_aarch64(environment)                                               \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
