#include <setjmp.h>

/* ppc32 SysV callee-saved state; see <astia/arch/setjmp.h> for the slot
 * layout.  r13 is the Astia thread pointer (TCB base, Variant I) and r2 is
 * the compiler TLS base the kernel derives from it (r13 + 0x7010); both are
 * non-volatile in practice and round-trip through the buffer.  In a
 * hard-float build the classic FPU's f14-f31 are non-volatile too, so a C
 * prologue that parks a value in them across setjmp must see it restored by
 * longjmp.  A soft-float build never uses them, and the ppc32 kernel keeps
 * MSR[FP] clear for user mode, so touching an FPR would raise an exception:
 * the save/restore is compiled only when the compiler reports a hard-float
 * ABI.  setjmp returns 0; longjmp restores
 * the frame and returns VALUE through the saved LR, with the value also
 * parked in slot 23 for the setjmp macro.  r0 is volatile scratch in both
 * bodies. */
__attribute__((naked, returns_twice)) int __astia_setjmp_ppc32(jmp_buf environment) {
    __asm__("stw 1, 0(3)\n\t"
            "stw 2, 4(3)\n\t"
            "stw 13, 8(3)\n\t"
            "stw 14, 12(3)\n\t"
            "stw 15, 16(3)\n\t"
            "stw 16, 20(3)\n\t"
            "stw 17, 24(3)\n\t"
            "stw 18, 28(3)\n\t"
            "stw 19, 32(3)\n\t"
            "stw 20, 36(3)\n\t"
            "stw 21, 40(3)\n\t"
            "stw 22, 44(3)\n\t"
            "stw 23, 48(3)\n\t"
            "stw 24, 52(3)\n\t"
            "stw 25, 56(3)\n\t"
            "stw 26, 60(3)\n\t"
            "stw 27, 64(3)\n\t"
            "stw 28, 68(3)\n\t"
            "stw 29, 72(3)\n\t"
            "stw 30, 76(3)\n\t"
            "stw 31, 80(3)\n\t"
            "mflr 0\n\t"
            "stw 0, 84(3)\n\t"
            "mfcr 0\n\t"
            "stw 0, 88(3)\n\t"
#if !defined(_SOFT_FLOAT) && !defined(__SOFTFP__)
            "stfd 14, 96(3)\n\t"
            "stfd 15, 104(3)\n\t"
            "stfd 16, 112(3)\n\t"
            "stfd 17, 120(3)\n\t"
            "stfd 18, 128(3)\n\t"
            "stfd 19, 136(3)\n\t"
            "stfd 20, 144(3)\n\t"
            "stfd 21, 152(3)\n\t"
            "stfd 22, 160(3)\n\t"
            "stfd 23, 168(3)\n\t"
            "stfd 24, 176(3)\n\t"
            "stfd 25, 184(3)\n\t"
            "stfd 26, 192(3)\n\t"
            "stfd 27, 200(3)\n\t"
            "stfd 28, 208(3)\n\t"
            "stfd 29, 216(3)\n\t"
            "stfd 30, 224(3)\n\t"
            "stfd 31, 232(3)\n\t"
#endif
            "li 3, 0\n\t"
            "blr");
}

__attribute__((naked, noreturn)) static void astia_longjmp_ppc32(jmp_buf environment,
                                                                 int     value) {
    __asm__("cmpwi 4, 0\n\t"
            "bne 1f\n\t"
            "li 4, 1\n"
            "1:\n\t"
#if !defined(_SOFT_FLOAT) && !defined(__SOFTFP__)
            "lfd 14, 96(3)\n\t"
            "lfd 15, 104(3)\n\t"
            "lfd 16, 112(3)\n\t"
            "lfd 17, 120(3)\n\t"
            "lfd 18, 128(3)\n\t"
            "lfd 19, 136(3)\n\t"
            "lfd 20, 144(3)\n\t"
            "lfd 21, 152(3)\n\t"
            "lfd 22, 160(3)\n\t"
            "lfd 23, 168(3)\n\t"
            "lfd 24, 176(3)\n\t"
            "lfd 25, 184(3)\n\t"
            "lfd 26, 192(3)\n\t"
            "lfd 27, 200(3)\n\t"
            "lfd 28, 208(3)\n\t"
            "lfd 29, 216(3)\n\t"
            "lfd 30, 224(3)\n\t"
            "lfd 31, 232(3)\n\t"
#endif
            "lwz 2, 4(3)\n\t"
            "lwz 13, 8(3)\n\t"
            "lwz 14, 12(3)\n\t"
            "lwz 15, 16(3)\n\t"
            "lwz 16, 20(3)\n\t"
            "lwz 17, 24(3)\n\t"
            "lwz 18, 28(3)\n\t"
            "lwz 19, 32(3)\n\t"
            "lwz 20, 36(3)\n\t"
            "lwz 21, 40(3)\n\t"
            "lwz 22, 44(3)\n\t"
            "lwz 23, 48(3)\n\t"
            "lwz 24, 52(3)\n\t"
            "lwz 25, 56(3)\n\t"
            "lwz 26, 60(3)\n\t"
            "lwz 27, 64(3)\n\t"
            "lwz 28, 68(3)\n\t"
            "lwz 29, 72(3)\n\t"
            "lwz 30, 76(3)\n\t"
            "lwz 31, 80(3)\n\t"
            "lwz 0, 84(3)\n\t"
            "mtlr 0\n\t"
            "lwz 0, 88(3)\n\t"
            "mtcr 0\n\t"
            "lwz 1, 0(3)\n\t"
            "mr 3, 4\n\t"
            "blr");
}

void longjmp(jmp_buf environment, int value) {
    const int result = value != 0 ? value : 1;

    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) result;

    astia_longjmp_ppc32(environment, result);
}
