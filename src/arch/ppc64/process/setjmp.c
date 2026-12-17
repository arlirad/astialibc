#include <setjmp.h>

/* ppc64 ELFv2 callee-saved state in jmp_buf slots:
 *   0 r1, 1 r2 (TOC), 2 r13 (thread pointer), 3..20 r14..r31,
 *   21 LR, 22 CR, 23 longjmp value.
 * setjmp returns 0; longjmp restores the frame and returns VALUE through the
 * saved LR, with the value also parked in slot 23 for the setjmp macro. */
__attribute__((naked)) int __astia_setjmp_ppc64(jmp_buf environment) {
    __asm__("std 1, 0(3)\n\t"
            "std 2, 8(3)\n\t"
            "std 13, 16(3)\n\t"
            "std 14, 24(3)\n\t"
            "std 15, 32(3)\n\t"
            "std 16, 40(3)\n\t"
            "std 17, 48(3)\n\t"
            "std 18, 56(3)\n\t"
            "std 19, 64(3)\n\t"
            "std 20, 72(3)\n\t"
            "std 21, 80(3)\n\t"
            "std 22, 88(3)\n\t"
            "std 23, 96(3)\n\t"
            "std 24, 104(3)\n\t"
            "std 25, 112(3)\n\t"
            "std 26, 120(3)\n\t"
            "std 27, 128(3)\n\t"
            "std 28, 136(3)\n\t"
            "std 29, 144(3)\n\t"
            "std 30, 152(3)\n\t"
            "std 31, 160(3)\n\t"
            "mflr 0\n\t"
            "std 0, 168(3)\n\t"
            "mfcr 0\n\t"
            "std 0, 176(3)\n\t"
            "li 3, 0\n\t"
            "blr");
}

__attribute__((naked, noreturn)) static void astia_longjmp_ppc64(jmp_buf environment,
                                                                int     value) {
    __asm__("cmpwi 4, 0\n\t"
            "bne 1f\n\t"
            "li 4, 1\n"
            "1:\n\t"
            "ld 1, 0(3)\n\t"
            "ld 2, 8(3)\n\t"
            "ld 13, 16(3)\n\t"
            "ld 14, 24(3)\n\t"
            "ld 15, 32(3)\n\t"
            "ld 16, 40(3)\n\t"
            "ld 17, 48(3)\n\t"
            "ld 18, 56(3)\n\t"
            "ld 19, 64(3)\n\t"
            "ld 20, 72(3)\n\t"
            "ld 21, 80(3)\n\t"
            "ld 22, 88(3)\n\t"
            "ld 23, 96(3)\n\t"
            "ld 24, 104(3)\n\t"
            "ld 25, 112(3)\n\t"
            "ld 26, 120(3)\n\t"
            "ld 27, 128(3)\n\t"
            "ld 28, 136(3)\n\t"
            "ld 29, 144(3)\n\t"
            "ld 30, 152(3)\n\t"
            "ld 31, 160(3)\n\t"
            "ld 0, 168(3)\n\t"
            "mtlr 0\n\t"
            "ld 0, 176(3)\n\t"
            "mtcr 0\n\t"
            "mr 3, 4\n\t"
            "blr");
}

void longjmp(jmp_buf environment, int value) {
    const int result = value != 0 ? value : 1;

    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) result;

    astia_longjmp_ppc64(environment, result);
}
