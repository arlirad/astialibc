#pragma once

/* RISC-V LP64 callee-saved state: ra, sp, s0-s11 and the longjmp value.
 * The compiler has no __builtin_setjmp for RISC-V, so the port owns the
 * primitive (src/arch/riscv64/process/setjmp.c). */
typedef unsigned long jmp_buf[16];

#define __ASTIA_JMP_BUF_VALUE_SLOT 15

int __astia_setjmp_riscv64(jmp_buf environment);

#define setjmp(environment)                                                            \
    (__astia_setjmp_riscv64(environment)                                                \
         ? (int) ((volatile unsigned long*) (environment))[__ASTIA_JMP_BUF_VALUE_SLOT] \
         : 0)
