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

/* POSIX saved-mask variants.  Astia's setjmp does not save the signal mask,
 * so the sig* forms are the same operation; the savemask argument is
 * accepted and ignored. */
typedef jmp_buf sigjmp_buf;
#define sigsetjmp(environment, savemask) ((void) (savemask), setjmp(environment))
#define siglongjmp(environment, value) longjmp(environment, value)

#ifdef __cplusplus
}
#endif
