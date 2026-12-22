#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* ARM EABI callee-saved state: r4-r11, sp, lr and the longjmp value.
 * The compiler's setjmp builtin fills the buffer; the value slot stays ours. */
typedef unsigned long jmp_buf[16];

#define __ASTIA_JMP_BUF_VALUE_SLOT 15

#define setjmp(environment)                                                            \
    (__builtin_setjmp((void**) (void*) (environment))                                  \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)

#ifdef __cplusplus
}
#endif
