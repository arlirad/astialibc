#include <setjmp.h>

/* MIPS O32 callee-saved state: s0-s7, sp, fp, ra and gp.  setjmp returns 0;
 * longjmp restores the frame and returns VALUE in $2 through the saved ra.
 * The assembler fills the jr delay slots. */
__attribute__((naked)) int __astia_setjmp_mips(jmp_buf environment) {
    __asm__("sw $16, 0($4)\n\t"
            "sw $17, 4($4)\n\t"
            "sw $18, 8($4)\n\t"
            "sw $19, 12($4)\n\t"
            "sw $20, 16($4)\n\t"
            "sw $21, 20($4)\n\t"
            "sw $22, 24($4)\n\t"
            "sw $23, 28($4)\n\t"
            "sw $29, 32($4)\n\t"
            "sw $30, 36($4)\n\t"
            "sw $31, 40($4)\n\t"
            "sw $28, 44($4)\n\t"
            "move $2, $0\n\t"
            "jr $31");
}

__attribute__((naked, noreturn)) static void astia_longjmp_mips(jmp_buf environment,
                                                                int     value) {
    __asm__("bnez $5, 1f\n\t"
            "li $5, 1\n"
            "1:\n\t"
            "lw $16, 0($4)\n\t"
            "lw $17, 4($4)\n\t"
            "lw $18, 8($4)\n\t"
            "lw $19, 12($4)\n\t"
            "lw $20, 16($4)\n\t"
            "lw $21, 20($4)\n\t"
            "lw $22, 24($4)\n\t"
            "lw $23, 28($4)\n\t"
            "lw $29, 32($4)\n\t"
            "lw $30, 36($4)\n\t"
            "lw $31, 40($4)\n\t"
            "lw $28, 44($4)\n\t"
            "move $2, $5\n\t"
            "jr $31");
}

void longjmp(jmp_buf environment, int value) {
    astia_longjmp_mips(environment, value != 0 ? value : 1);
}
