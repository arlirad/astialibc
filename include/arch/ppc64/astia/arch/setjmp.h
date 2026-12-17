#pragma once

/* ppc64 ELFv2 callee-saved state in jmp_buf slots:
 *   0 r1, 1 r2 (TOC), 2 r13 (thread pointer), 3..20 r14..r31,
 *   21 LR, 22 CR, 23 longjmp value,
 *   24..41 f14..f31, 42..53 the vector halves of v20..v31 (VSR20..31).
 * r13 is the reserved thread pointer and non-volatile in ELFv2, and f14-f31
 * and v20-v31 are non-volatile too, so a C prologue that keeps a value in
 * them across setjmp must see it restored by longjmp.  The compiler has no
 * __builtin_setjmp for PowerPC, so the port owns the primitive
 * (src/arch/ppc64/process/setjmp.c). */
typedef unsigned long jmp_buf[54];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_ppc64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_ppc64(environment)                                                 \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
