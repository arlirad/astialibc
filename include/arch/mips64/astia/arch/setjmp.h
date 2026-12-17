#pragma once

/* MIPS N64 callee-saved state: s0-s7, sp, fp and ra.  gp is not part of the
 * N64 callee-saved set.  Slot 23 carries the longjmp value, uniform with the
 * O32 and AArch64 ports.  The compiler has no __builtin_setjmp for MIPS, so
 * the port owns the primitive (src/arch/mips64/process/setjmp.c). */
typedef unsigned long jmp_buf[24];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_mips64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_mips64(environment)                                                 \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
