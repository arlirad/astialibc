#include <math.h>

/* ppc64 math symbols the compiler would otherwise lower inline.  A
 * freestanding libc must still define them for code built with
 * -fno-builtin; the arch layer starts with the ones userland needs today. */
double fabs(double value) {
    union {
        double             d;
        unsigned long long bits;
    } v = {value};

    v.bits &= 0x7fffffffffffffffULL;

    return v.d;
}
