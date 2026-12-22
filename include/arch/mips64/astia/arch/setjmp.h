#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* MIPS N64 callee-saved state: s0-s7, sp, fp and ra.  gp is not saved: N64
 * has no gp base convention (saving it would be harmless, but it is not
 * callee-saved).  longjmp returns its value in $2 through the saved ra and
 * also parks it in slot 23, which the setjmp macro reads back; the slot
 * keeps the buffer uniform with the O32 and AArch64 ports.  The compiler has
 * no __builtin_setjmp for MIPS, so the port owns the primitive
 * (src/arch/mips64/process/setjmp.c). */
typedef unsigned long jmp_buf[24];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_mips64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_mips64(environment)                                                \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
