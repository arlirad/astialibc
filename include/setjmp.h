#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long jmp_buf[8];

#define __ASTIA_JMP_BUF_VALUE_SLOT 7

#define setjmp(environment)                                                            \
    (__builtin_setjmp((void**) (void*) (environment))                                  \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
void longjmp(jmp_buf environment, int value) __attribute__((noreturn));

/* POSIX variants that never save the signal mask.  Astia's setjmp does not
 * save it either, so they are the same operation. */
#define _setjmp(environment) setjmp(environment)
#define _longjmp(environment, value) longjmp(environment, value)

#ifdef __cplusplus
}
#endif
