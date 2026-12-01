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

#define WRAP1(name)                      \
    double name(double value) {          \
        return __builtin_##name(value);  \
    }

#define WRAP1F(name)                     \
    float name(float value) {            \
        return __builtin_##name(value);  \
    }

#define WRAP2(name)                          \
    double name(double left, double right) { \
        return __builtin_##name(left, right);\
    }

#define WRAP2F(name)                        \
    float name(float left, float right) {   \
        return __builtin_##name(left, right);\
    }

WRAP1(acos)
WRAP1(asin)
WRAP1(atan)
WRAP1(cosh)
WRAP1(sinh)
WRAP1(tanh)
WRAP1(log10)
WRAP1(log1p)
WRAP1(log2)
WRAP1(exp2)
WRAP1(logb)
WRAP1(round)
WRAP1(trunc)
WRAP1(cbrt)
WRAP1(expm1)
WRAP1(erf)
WRAP1(erfc)
WRAP1(lgamma)
WRAP1(tgamma)

WRAP2(atan2)
WRAP2(copysign)
WRAP2(fmin)
WRAP2(fmax)
WRAP2(hypot)
WRAP2(fdim)
WRAP2(remainder)
WRAP2(nextafter)

WRAP1F(acosf)
WRAP1F(asinf)
WRAP1F(atanf)
WRAP1F(coshf)
WRAP1F(sinhf)
WRAP1F(tanhf)
WRAP1F(log10f)
WRAP1F(log1pf)
WRAP1F(log2f)
WRAP1F(exp2f)
WRAP1F(logbf)
WRAP1F(roundf)
WRAP1F(truncf)
WRAP1F(cbrtf)
WRAP1F(expm1f)
WRAP1F(erff)
WRAP1F(erfcf)
WRAP1F(lgammaf)
WRAP1F(tgammaf)

WRAP2F(atan2f)
WRAP2F(copysignf)
WRAP2F(fminf)
WRAP2F(fmaxf)
WRAP2F(hypotf)
WRAP2F(fdimf)
WRAP2F(remainderf)
WRAP2F(nextafterf)

double fma(double x, double y, double z) {
    return __builtin_fma(x, y, z);
}

float fmaf(float x, float y, float z) {
    return __builtin_fmaf(x, y, z);
}

double modf(double value, double* integer) {
    return __builtin_modf(value, integer);
}

float modff(float value, float* integer) {
    return __builtin_modff(value, integer);
}

int ilogb(double value) {
    return __builtin_ilogb(value);
}

int ilogbf(float value) {
    return __builtin_ilogbf(value);
}

double scalbn(double value, int exponent) {
    return __builtin_scalbn(value, exponent);
}

float scalbnf(float value, int exponent) {
    return __builtin_scalbnf(value, exponent);
}

double nan(const char* tag) {
    (void) tag;
    return __builtin_nan("");
}

float nanf(const char* tag) {
    (void) tag;
    return __builtin_nanf("");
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
