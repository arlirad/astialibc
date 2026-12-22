#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* x86_64 uses the compiler's setjmp builtin; the buffer holds the callee
 * saved registers and the longjmp value. */
typedef unsigned long jmp_buf[8];

#define __ASTIA_JMP_BUF_VALUE_SLOT 7

#define setjmp(environment)                                                            \
    (__builtin_setjmp((void**) (void*) (environment))                                  \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
