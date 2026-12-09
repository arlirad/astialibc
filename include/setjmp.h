#pragma once

#include <astia/arch/setjmp.h>

#ifdef __cplusplus
extern "C" {
#endif

void longjmp(jmp_buf environment, int value) __attribute__((noreturn));

/* POSIX variants that never save the signal mask.  Astia's setjmp does not
 * save it either, so they are the same operation. */
#define _setjmp(environment) setjmp(environment)
#define _longjmp(environment, value) longjmp(environment, value)

#ifdef __cplusplus
}
#endif
