#include <math.h>
#include <stdint.h>
#include <string.h>

double fabs(double value) {
    return __builtin_fabs(value);
}

double floor(double value) {
    return __builtin_floor(value);
}

double ceil(double value) {
    return __builtin_ceil(value);
}

double sqrt(double value) {
    return __builtin_sqrt(value);
}

double pow(double base, double exponent) {
    return __builtin_pow(base, exponent);
}

double sin(double value) {
    return __builtin_sin(value);
}

double cos(double value) {
    return __builtin_cos(value);
}

double tan(double value) {
    return __builtin_tan(value);
}

double log(double value) {
    return __builtin_log(value);
}

double exp(double value) {
    return __builtin_exp(value);
}

double fmod(double numerator, double denominator) {
    return __builtin_fmod(numerator, denominator);
}

double ldexp(double value, int exponent) {
    return __builtin_ldexp(value, exponent);
}

double frexp(double value, int* exponent) {
    uint64_t bits;
    int      biased;

    memcpy(&bits, &value, sizeof bits);
    biased = (int) ((bits >> 52) & 0x7ff);

    if (biased == 0) {
        if ((bits & 0xfffffffffffffULL) == 0) {
            *exponent = 0;
            return value;
        }

        /* Subnormal: scale into the normal range, then undo the scale. */
        value *= 0x1p54;
        memcpy(&bits, &value, sizeof bits);
        biased = (int) ((bits >> 52) & 0x7ff) - 54;
    }
    else if (biased == 0x7ff) {
        /* Infinity and NaN have no meaningful exponent. */
        *exponent = 0;
        return value;
    }

    *exponent = biased - 1022;
    bits      = (bits & 0x800fffffffffffffULL) | (1022ULL << 52);
    memcpy(&value, &bits, sizeof value);

    return value;
}
