#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* MIPS O32 callee-saved state: s0-s7, sp, fp, ra and gp.  The compiler has
 * no __builtin_setjmp for MIPS, so the port owns the primitive
 * (src/arch/mips/process/setjmp.c). */
typedef unsigned long jmp_buf[24];

int __astia_setjmp_mips(jmp_buf environment);

#define setjmp(environment) __astia_setjmp_mips(environment)

#ifdef __cplusplus
}
#endif
