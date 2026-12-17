#include <setjmp.h>

/* MIPS N64 callee-saved state: s0-s7, sp, fp and ra, each 8 bytes.  gp is not
 * callee-saved on N64.  setjmp returns 0; longjmp restores the frame and
 * returns VALUE in $2 through the saved ra, with the value also parked in
 * slot 23 for the setjmp macro.  The assembler fills the jr delay slots. */
__attribute__((naked)) int __astia_setjmp_mips64(jmp_buf environment) {
    __asm__("sd $16, 0($4)\n\t"
            "sd $17, 8($4)\n\t"
            "sd $18, 16($4)\n\t"
            "sd $19, 24($4)\n\t"
            "sd $20, 32($4)\n\t"
            "sd $21, 40($4)\n\t"
            "sd $22, 48($4)\n\t"
            "sd $23, 56($4)\n\t"
            "sd $29, 64($4)\n\t"
            "sd $30, 72($4)\n\t"
            "sd $31, 80($4)\n\t"
            "move $2, $0\n\t"
            "jr $31");
}

__attribute__((naked, noreturn)) static void astia_longjmp_mips64(jmp_buf environment,
                                                                  int     value) {
    __asm__("bnez $5, 1f\n\t"
            "li $5, 1\n"
            "1:\n\t"
            "ld $16, 0($4)\n\t"
            "ld $17, 8($4)\n\t"
            "ld $18, 16($4)\n\t"
            "ld $19, 24($4)\n\t"
            "ld $20, 32($4)\n\t"
            "ld $21, 40($4)\n\t"
            "ld $22, 48($4)\n\t"
            "ld $23, 56($4)\n\t"
            "ld $29, 64($4)\n\t"
            "ld $30, 72($4)\n\t"
            "ld $31, 80($4)\n\t"
            "move $2, $5\n\t"
            "jr $31");
}

void longjmp(jmp_buf environment, int value) {
    const int result = value != 0 ? value : 1;

    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) result;

    astia_longjmp_mips64(environment, result);
}
