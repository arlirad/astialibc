#include <setjmp.h>

#if defined(__aarch64__)

/* AAPCS64 callee-saved state: x19-x28, x29, x30 and sp.  The compiler has no
 * __builtin_setjmp for AArch64, so the port owns the primitive. */
__attribute__((naked)) int __astia_setjmp_aarch64(jmp_buf environment) {
    __asm__("stp x19, x20, [x0, #0]\n\t"
            "stp x21, x22, [x0, #16]\n\t"
            "stp x23, x24, [x0, #32]\n\t"
            "stp x25, x26, [x0, #48]\n\t"
            "stp x27, x28, [x0, #64]\n\t"
            "stp x29, x30, [x0, #80]\n\t"
            "mov x9, sp\n\t"
            "str x9, [x0, #96]\n\t"
            "mov w0, #0\n\t"
            "ret");
}

__attribute__((naked, noreturn)) static void astia_longjmp_aarch64(jmp_buf environment,
                                                                   int     value) {
    __asm__("ldp x19, x20, [x0, #0]\n\t"
            "ldp x21, x22, [x0, #16]\n\t"
            "ldp x23, x24, [x0, #32]\n\t"
            "ldp x25, x26, [x0, #48]\n\t"
            "ldp x27, x28, [x0, #64]\n\t"
            "ldp x29, x30, [x0, #80]\n\t"
            "ldr x9, [x0, #96]\n\t"
            "mov sp, x9\n\t"
            "mov w0, w1\n\t"
            "ret");
}

void longjmp(jmp_buf environment, int value) {
    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) (value != 0 ? value : 1);

    astia_longjmp_aarch64(environment, value != 0 ? value : 1);
}

#else

void longjmp(jmp_buf environment, int value) {
    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) (value != 0 ? value : 1);

    __builtin_longjmp((void**) (void*) environment, 1);
}

#endif
