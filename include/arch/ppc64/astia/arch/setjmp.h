#pragma once

/* ppc64 ELFv2 callee-saved state: r1 (SP), r2 (TOC), r13-r31, LR and CR.
 * r13 is the reserved thread pointer and non-volatile in ELFv2.  The
 * compiler has no __builtin_setjmp for PowerPC, so the port owns the
 * primitive (src/arch/ppc64/process/setjmp.c).  longjmp returns VALUE through
 * the saved LR and also parks it in slot 23, which the setjmp macro reads
 * back. */
typedef unsigned long jmp_buf[24];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_ppc64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_ppc64(environment)                                                  \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
