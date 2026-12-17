#include <setjmp.h>

/* SPARC V9 window state: %sp, %fp, %o7/%i7 return addresses, %l0-%l7 and
 * %i0-%i5.  Slots are 8 bytes on LP64 and the longjmp value lives in slot 23.
 * longjmp rewrites its own window with the saved state and retls into the
 * setjmp call site, exactly like the C library's classic approach. */
__attribute__((naked)) int __astia_setjmp_sparc64(jmp_buf environment) {
    __asm__("stx %sp, [%o0 + 0]\n\t"
            "stx %fp, [%o0 + 8]\n\t"
            "stx %o7, [%o0 + 16]\n\t"
            "stx %i7, [%o0 + 24]\n\t"
            "stx %l0, [%o0 + 32]\n\t"
            "stx %l1, [%o0 + 40]\n\t"
            "stx %l2, [%o0 + 48]\n\t"
            "stx %l3, [%o0 + 56]\n\t"
            "stx %l4, [%o0 + 64]\n\t"
            "stx %l5, [%o0 + 72]\n\t"
            "stx %l6, [%o0 + 80]\n\t"
            "stx %l7, [%o0 + 88]\n\t"
            "stx %i0, [%o0 + 96]\n\t"
            "stx %i1, [%o0 + 104]\n\t"
            "stx %i2, [%o0 + 112]\n\t"
            "stx %i3, [%o0 + 120]\n\t"
            "stx %i4, [%o0 + 128]\n\t"
            "stx %i5, [%o0 + 136]\n\t"
            "retl\n\t"
            "mov %g0, %o0");
}

__attribute__((naked, noreturn)) static void astia_longjmp_sparc64(jmp_buf environment,
                                                                   int     value) {
    __asm__("stx %o1, [%o0 + 184]\n\t"
            "ldx [%o0 + 0], %sp\n\t"
            "ldx [%o0 + 8], %fp\n\t"
            "ldx [%o0 + 16], %o7\n\t"
            "ldx [%o0 + 24], %i7\n\t"
            "ldx [%o0 + 32], %l0\n\t"
            "ldx [%o0 + 40], %l1\n\t"
            "ldx [%o0 + 48], %l2\n\t"
            "ldx [%o0 + 56], %l3\n\t"
            "ldx [%o0 + 64], %l4\n\t"
            "ldx [%o0 + 72], %l5\n\t"
            "ldx [%o0 + 80], %l6\n\t"
            "ldx [%o0 + 88], %l7\n\t"
            "ldx [%o0 + 96], %i0\n\t"
            "ldx [%o0 + 104], %i1\n\t"
            "ldx [%o0 + 112], %i2\n\t"
            "ldx [%o0 + 120], %i3\n\t"
            "ldx [%o0 + 128], %i4\n\t"
            "ldx [%o0 + 136], %i5\n\t"
            "retl\n\t"
            "ldx [%o0 + 184], %o0");
}

void longjmp(jmp_buf environment, int value) {
    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) (value != 0 ? value : 1);

    astia_longjmp_sparc64(environment, value != 0 ? value : 1);
}
