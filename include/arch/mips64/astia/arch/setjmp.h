#pragma once

/* MIPS N64 callee-saved state: s0-s7, sp, fp, ra and gp.  The compiler has
 * no __builtin_setjmp for MIPS, so the port owns the primitive
 * (src/arch/mips64/process/setjmp.c). */
typedef unsigned long jmp_buf[12];

int __astia_setjmp_mips64(jmp_buf environment);

#define setjmp(environment) __astia_setjmp_mips64(environment)
