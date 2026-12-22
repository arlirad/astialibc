#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* SPARC V8 window state: %sp, %fp, %o7/%i7 return addresses, %l0-%l7 and
 * %i0-%i5, plus the longjmp value.  The compiler has no __builtin_setjmp
 * for SPARC, so the port owns the primitive (src/arch/sparc/process/setjmp.c). */
typedef unsigned long jmp_buf[24];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_sparc(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_sparc(environment)                                                 \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
