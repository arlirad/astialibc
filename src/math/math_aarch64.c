/*
 * AArch64 rounding helpers the imported math library does not cover.
 *
 * The rest of the double-precision library comes from musl (third_party/musl-math);
 * nearbyint and lrint were left out because they need <fenv.h>, which this
 * libc does not provide yet.
 */
#include <math.h>

double nearbyint(double value) {
    return __builtin_nearbyint(value);
}

double fma(double x, double y, double z) {
    return __builtin_fma(x, y, z);
}

long int lrint(double value) {
    return (long int) __builtin_rint(value);
}
