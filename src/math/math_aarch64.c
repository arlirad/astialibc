/*
 * AArch64 subset of the C math library.
 *
 * The x86 implementation is x87/SSE assembly; AArch64 gets the same double
 * API from the compiler's instruction-level builtins.  Transcendental
 * functions that need polynomial implementations are still missing and link
 * with the long-double port.
 */
#include <math.h>

double fabs(double value) {
    return __builtin_fabs(value);
}

double floor(double value) {
    return __builtin_floor(value);
}

double ceil(double value) {
    return __builtin_ceil(value);
}

double trunc(double value) {
    return __builtin_trunc(value);
}

double round(double value) {
    return __builtin_round(value);
}

double rint(double value) {
    return __builtin_rint(value);
}

double nearbyint(double value) {
    return __builtin_nearbyint(value);
}

double sqrt(double value) {
    return __builtin_sqrt(value);
}

double copysign(double magnitude, double sign) {
    return __builtin_copysign(magnitude, sign);
}

double fmin(double left, double right) {
    return __builtin_fmin(left, right);
}

double fmax(double left, double right) {
    return __builtin_fmax(left, right);
}

long int lround(double value) {
    return (long int) __builtin_round(value);
}

long long int llround(double value) {
    return (long long int) __builtin_round(value);
}

long int lrint(double value) {
    return (long int) __builtin_rint(value);
}

long long int llrint(double value) {
    return (long long int) __builtin_rint(value);
}

double fmod(double numerator, double denominator) {
    if (denominator == 0.0)
        return __builtin_nan("");

    return numerator - __builtin_trunc(numerator / denominator) * denominator;
}

double remainder(double numerator, double denominator) {
    if (denominator == 0.0)
        return __builtin_nan("");

    double quotient = __builtin_round(numerator / denominator);

    return numerator - quotient * denominator;
}

double ldexp(double value, int exponent) {
    while (exponent > 0) {
        value *= 2.0;

        --exponent;
    }

    while (exponent < 0) {
        value *= 0.5;

        ++exponent;
    }

    return value;
}

double scalbn(double value, int exponent) {
    return ldexp(value, exponent);
}

double scalbln(double value, long int exponent) {
    return ldexp(value, (int) exponent);
}

double frexp(double value, int* exponent) {
    int e = 0;

    if (value == 0.0 || __builtin_isinf(value) || __builtin_isnan(value)) {
        if (exponent != 0)
            *exponent = 0;

        return value;
    }

    while (__builtin_fabs(value) >= 1.0) {
        value *= 0.5;

        ++e;
    }

    while (__builtin_fabs(value) < 0.5) {
        value *= 2.0;

        --e;
    }

    if (exponent != 0)
        *exponent = e;

    return value;
}

double modf(double value, double* integral) {
    double whole = __builtin_trunc(value);

    if (integral != 0)
        *integral = whole;

    return value - whole;
}
