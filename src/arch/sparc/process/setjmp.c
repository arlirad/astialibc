#include <setjmp.h>

/* SPARC V8 window state: %sp, %fp, %o7/%i7 return addresses, %l0-%l7 and
 * %i0-%i5.  longjmp rewrites its own window with the saved state and retls
 * into the setjmp call site, exactly like the C library's classic approach. */
__attribute__((naked)) int __astia_setjmp_sparc(jmp_buf environment) {
    __asm__("st %sp, [%o0 + 0]\n\t"
            "st %fp, [%o0 + 4]\n\t"
            "st %o7, [%o0 + 8]\n\t"
            "st %i7, [%o0 + 12]\n\t"
            "st %l0, [%o0 + 16]\n\t"
            "st %l1, [%o0 + 20]\n\t"
            "st %l2, [%o0 + 24]\n\t"
            "st %l3, [%o0 + 28]\n\t"
            "st %l4, [%o0 + 32]\n\t"
            "st %l5, [%o0 + 36]\n\t"
            "st %l6, [%o0 + 40]\n\t"
            "st %l7, [%o0 + 44]\n\t"
            "st %i0, [%o0 + 48]\n\t"
            "st %i1, [%o0 + 52]\n\t"
            "st %i2, [%o0 + 56]\n\t"
            "st %i3, [%o0 + 60]\n\t"
            "st %i4, [%o0 + 64]\n\t"
            "st %i5, [%o0 + 68]\n\t"
            "retl\n\t"
            "mov %g0, %o0");
}

__attribute__((naked, noreturn)) static void astia_longjmp_sparc(jmp_buf environment,
                                                                 int     value) {
    __asm__("st %o1, [%o0 + 92]\n\t"
            "ld [%o0 + 0], %sp\n\t"
            "ld [%o0 + 4], %fp\n\t"
            "ld [%o0 + 8], %o7\n\t"
            "ld [%o0 + 12], %i7\n\t"
            "ld [%o0 + 16], %l0\n\t"
            "ld [%o0 + 20], %l1\n\t"
            "ld [%o0 + 24], %l2\n\t"
            "ld [%o0 + 28], %l3\n\t"
            "ld [%o0 + 32], %l4\n\t"
            "ld [%o0 + 36], %l5\n\t"
            "ld [%o0 + 40], %l6\n\t"
            "ld [%o0 + 44], %l7\n\t"
            "ld [%o0 + 48], %i0\n\t"
            "ld [%o0 + 52], %i1\n\t"
            "ld [%o0 + 56], %i2\n\t"
            "ld [%o0 + 60], %i3\n\t"
            "ld [%o0 + 64], %i4\n\t"
            "ld [%o0 + 68], %i5\n\t"
            "retl\n\t"
            "ld [%o0 + 92], %o0");
}

void longjmp(jmp_buf environment, int value) {
    ((volatile unsigned long*) environment)[__ASTIA_JMP_BUF_VALUE_SLOT] =
        (unsigned long) (value != 0 ? value : 1);

    astia_longjmp_sparc(environment, value != 0 ? value : 1);
}
