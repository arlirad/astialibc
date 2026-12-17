#pragma once

/* SPARC V9 window state: %sp, %fp, %o7/%i7 return addresses, %l0-%l7 and
 * %i0-%i5, plus the longjmp value.  Slots are 8 bytes on LP64.  The compiler
 * has no __builtin_setjmp for SPARC, so the port owns the primitive
 * (src/arch/sparc64/process/setjmp.c). */
typedef unsigned long jmp_buf[24];

#define __ASTIA_JMP_BUF_VALUE_SLOT 23

int __astia_setjmp_sparc64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_sparc64(environment)                                                \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
