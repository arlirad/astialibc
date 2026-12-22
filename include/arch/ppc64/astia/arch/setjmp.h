#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* ppc64 ELFv2 callee-saved state in jmp_buf slots:
 *   0 r1, 1 r2 (TOC), 2 r13 (thread pointer), 3..20 r14..r31,
 *   21 LR, 22 CR, 23 longjmp value,
 *   24..47 v20..v31, 16 bytes each (the buffer is 16-byte aligned),
 *   48..53 f14..f19.
 * r13 is the reserved thread pointer and non-volatile in ELFv2, and f14-f31
 * and v20-v31 are non-volatile too, so a C prologue that keeps a value in
 * them across setjmp must see it restored by longjmp.  v20-v31 save both
 * doublewords; f14-f19 are not part of that range and are saved with stfd.  The compiler
 * has no
 * __builtin_setjmp for PowerPC, so the port owns the primitive
 * (src/arch/ppc64/process/setjmp.c). */
typedef unsigned long jmp_buf[54] __attribute__((aligned(16)));

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

__attribute__((returns_twice)) int __astia_setjmp_ppc64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_ppc64(environment)                                                 \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
