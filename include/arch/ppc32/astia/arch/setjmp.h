#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* ppc32 SysV callee-saved state in jmp_buf slots:
 *   0 r1, 1 r2 (compiler TLS base), 2 r13 (Astia thread pointer),
 *   3..20 r14..r31, 21 LR, 22 CR, 23 longjmp value,
 *   24..59 f14..f31, 18 doubles (the buffer is 8-byte aligned).
 *
 * The kernel thread pointer is r13 (TCB base, TLS image at r13 + 16) and r2
 * is the compiler TLS base derived from it (r13 + 0x7010); both are
 * non-volatile in practice, so setjmp/longjmp round-trip them.  f14-f31 are
 * non-volatile under the SysV ABI and are saved with stfd/lfd in hard-float
 * builds; a soft-float build never uses them, and the kernel keeps MSR[FP]
 * clear for user mode, so touching an FPR there would raise an exception.
 * No Altivec or VSX is targeted, so there is no vector state to preserve.
 *
 * The compiler has no __builtin_setjmp for PowerPC, so the port owns the
 * primitive (src/arch/ppc32/process/setjmp.c). */
typedef unsigned long jmp_buf[60] __attribute__((aligned(8)));

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

__attribute__((returns_twice)) int __astia_setjmp_ppc32(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_ppc32(environment)                                                 \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
