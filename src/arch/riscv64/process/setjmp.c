#include <setjmp.h>

/* RISC-V LP64 callee-saved state: ra, sp, s0-s11.  The compiler has no
 * __builtin_setjmp for RISC-V, so the port owns the primitive. */
__attribute__((naked)) int __astia_setjmp_riscv64(jmp_buf environment) {
    __asm__("sd ra, 0(a0)\n\t"
            "sd sp, 8(a0)\n\t"
            "sd s0, 16(a0)\n\t"
            "sd s1, 24(a0)\n\t"
            "sd s2, 32(a0)\n\t"
            "sd s3, 40(a0)\n\t"
            "sd s4, 48(a0)\n\t"
            "sd s5, 56(a0)\n\t"
            "sd s6, 64(a0)\n\t"
            "sd s7, 72(a0)\n\t"
            "sd s8, 80(a0)\n\t"
            "sd s9, 88(a0)\n\t"
            "sd s10, 96(a0)\n\t"
            "sd s11, 104(a0)\n\t"
            "li a0, 0\n\t"
            "ret");
}

__attribute__((naked, noreturn)) static void astia_longjmp_riscv64(jmp_buf environment,
                                                                   int     value) {
    __asm__("ld ra, 0(a0)\n\t"
            "ld sp, 8(a0)\n\t"
            "ld s0, 16(a0)\n\t"
            "ld s1, 24(a0)\n\t"
            "ld s2, 32(a0)\n\t"
            "ld s3, 40(a0)\n\t"
            "ld s4, 48(a0)\n\t"
            "ld s5, 56(a0)\n\t"
            "ld s6, 64(a0)\n\t"
            "ld s7, 72(a0)\n\t"
            "ld s8, 80(a0)\n\t"
            "ld s9, 88(a0)\n\t"
            "ld s10, 96(a0)\n\t"
            "ld s11, 104(a0)\n\t"
            "mv a0, a1\n\t"
            "ret");
}

void longjmp(jmp_buf environment, int value) {
    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) (value != 0 ? value : 1);

    astia_longjmp_riscv64(environment, value != 0 ? value : 1);
}
