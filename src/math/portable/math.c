/*
 * Portable C math library, shared by every architecture that does not have
 * a hardware-specialised implementation.
 *
 * Everything is built from:
 *
 *   - exact bit manipulation for rounding, decomposition and scaling,
 *   - FMA-based Cody-Waite reduction where cancellation matters,
 *   - Taylor/minimax polynomials on a reduced interval,
 *   - exp/log as the backbone for pow and the hyperbolic functions.
 *
 * sqrt uses Newton iteration and rint/nearbyint the round-to-nearest-even C
 * implementation, so the file makes no hardware assumption at all.
 *
 * The single-precision entry points at the end evaluate the double algorithm
 * and round once to float.  For the transcendental functions that is a
 * double rounding: the exact result is rounded to double and then to float,
 * which can differ from the correctly rounded float in the last bit.  The C
 * standard allows this; fmaf is per-arch because a wrapper cannot be fused.
 */
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define A64_PI 3.14159265358979323846
#define A64_PI_2 1.57079632679489661923
#define A64_LN2 0.69314718055994530942
#define A64_LN2_HI 6.93147180369123816490e-01
#define A64_LN2_LO 1.90821492927058770002e-10
#define A64_INV_LN2 1.44269504088896338700
#define A64_INV_SQRT_PI 0.56418958354775628695

static uint64_t a64_bits(double value) {
    union {
        double   f;
        uint64_t i;
    } shape;

    shape.f = value;

    return shape.i;
}

static double a64_from_bits(uint64_t value) {
    union {
        double   f;
        uint64_t i;
    } shape;

    shape.i = value;

    return shape.f;
}

static int a64_exponent_of(double value) {
    return (int) ((a64_bits(value) >> 52) & 0x7ff) - 1023;
}

static double a64_with_exponent(double value, int exponent) {
    const uint64_t sign     = a64_bits(value) & 0x8000000000000000ull;
    const uint64_t mantissa = a64_bits(value) & 0x000fffffffffffffull;

    return a64_from_bits(sign | ((uint64_t) (exponent + 1023) << 52) | mantissa);
}

/* Truncate toward zero.  The caller has a finite value. */
static double a64_truncate(double value) {
    const uint64_t raw = a64_bits(value);

    const int exponent = a64_exponent_of(value);

    if (exponent >= 52)
        return value;

    if (exponent < 0)
        return a64_from_bits(raw & 0x8000000000000000ull);

    const uint64_t fraction = 0x000fffffffffffffull >> exponent;

    return a64_from_bits(raw & ~fraction);
}

/* (m, e) with value = m * 2^e and m in [0.5, 1), for finite non-zero. */
static void a64_split(double value, double* mantissa, int* exponent) {
    uint64_t raw = a64_bits(value);

    int e = (int) ((raw >> 52) & 0x7ff);

    if (e == 0) {
        /* Subnormal: scale into the normal range first. */
        value = a64_from_bits(raw) * 0x1p64;
        raw   = a64_bits(value);
        e     = (int) ((raw >> 52) & 0x7ff) - 64;
    }

    *mantissa = a64_from_bits((raw & 0x000fffffffffffffull) | 0x3fe0000000000000ull);
    *exponent = e - 1022;
}

/* The exported fma lives in fma_aarch64.c: a local definition makes clang
 * inline it back into every __builtin_fma call and then give up on the path as
 * unreachable. */
static double a64_fma(double x, double y, double z) {
    return __builtin_fma(x, y, z);
}

/* Reduce value modulo pi/2; returns the remainder in [-pi/4, pi/4]. */
static double a64_reduce_pi_2(double value, int* quadrant) {
    /* The first product's rounding error is exact with FMA, so the two-part
     * pi/2 keeps the reduced argument accurate while the quadrant index fits
     * comfortably in the fraction. */
    const double scaled = value * (2.0 / A64_PI);
    const double n =
        scaled >= 0.0 ? a64_truncate(scaled + 0.5) : a64_truncate(scaled - 0.5);

    double reduced = a64_fma(-n, 1.5707963267948966, value);

    reduced -= n * 6.123233995736766e-17;

    if (quadrant != NULL)
        *quadrant = (int) ((int64_t) n & 3);

    return reduced;
}

static double a64_sin_kernel(double r) {
    const double z = r * r;

    return r * (1.0 +
                z * (-1.0 / 6.0 +
                     z * (1.0 / 120.0 +
                          z * (-1.0 / 5040.0 +
                               z * (1.0 / 362880.0 +
                                    z * (-1.0 / 39916800.0 +
                                         z * (1.0 / 6227020800.0 +
                                              z * (-1.0 / 1307674368000.0 +
                                                   z * (1.0 / 355687428096000.0)))))))));
}

static double a64_cos_kernel(double r) {
    const double z = r * r;

    return 1.0 + z * (-0.5 +
                      z * (1.0 / 24.0 +
                           z * (-1.0 / 720.0 +
                                z * (1.0 / 40320.0 +
                                     z * (-1.0 / 3628800.0 +
                                          z * (1.0 / 479001600.0 +
                                               z * (-1.0 / 87178291200.0 +
                                                    z * (1.0 / 20922789888000.0 +
                                                         z * (-1.0 /
                                                              6402373705728000.0)))))))));
}

double fabs(double value) {
    return a64_from_bits(a64_bits(value) & 0x7fffffffffffffffull);
}

double copysign(double magnitude, double sign) {
    return a64_from_bits((a64_bits(magnitude) & 0x7fffffffffffffffull) |
                         (a64_bits(sign) & 0x8000000000000000ull));
}

double fmin(double left, double right) {
    if (isnan(left))
        return right;

    if (isnan(right))
        return left;

    return left < right ? left : right;
}

double fmax(double left, double right) {
    if (isnan(left))
        return right;

    if (isnan(right))
        return left;

    return left > right ? left : right;
}

double fdim(double left, double right) {
    if (isnan(left) || isnan(right))
        return NAN;

    return left > right ? left - right : 0.0;
}

double nan(const char* tag) {
    (void) tag;

    return a64_from_bits(0x7ff8000000000000ull);
}

double nextafter(double from, double to) {
    uint64_t raw = 0;

    if (isnan(from) || isnan(to))
        return from + to;

    if (from == to)
        return to;

    raw = a64_bits(from);

    if (from == 0.0)
        return a64_from_bits((a64_bits(to) & 0x8000000000000000ull) | 1ull);

    if ((from < to) == (from > 0.0))
        ++raw;
    else
        --raw;

    return a64_from_bits(raw);
}

double floor(double value) {
    const double truncated = a64_truncate(value);

    if (truncated != value && value < 0.0)
        return truncated - 1.0;

    return truncated;
}

double ceil(double value) {
    const double truncated = a64_truncate(value);

    if (truncated != value && value > 0.0)
        return truncated + 1.0;

    return truncated;
}

double trunc(double value) {
    return a64_truncate(value);
}

double round(double value) {
    const double truncated = a64_truncate(value);
    const double fraction  = value - truncated;

    if (fraction >= 0.5)
        return truncated + 1.0;

    if (fraction <= -0.5)
        return truncated - 1.0;

    return truncated;
}

long int lround(double value) {
    return (long int) round(value);
}

long long int llround(double value) {
    return (long long int) round(value);
}

double nearbyint(double value) {
    /* Round half to even without a hardware rounding instruction.  The
     * dynamic rounding mode is ignored: this is round-to-nearest only, so
     * rint (which shares it) is correct in the default mode. */
    const double truncated = a64_truncate(value);
    const double fraction  = value - truncated;
    const double magnitude = fraction < 0.0 ? -fraction : fraction;

    if (magnitude > 0.5)
        return truncated + (value < 0.0 ? -1.0 : 1.0);

    if (magnitude == 0.5 && fmod(truncated, 2.0) != 0.0)
        return truncated + (value < 0.0 ? -1.0 : 1.0);

    return truncated;
}

double rint(double value) {
    return nearbyint(value);
}

long int lrint(double value) {
    return (long int) rint(value);
}

long long int llrint(double value) {
    return (long long int) rint(value);
}

double sqrt(double value) {
    /* No hardware square root is assumed: Newton iteration from an
     * exponent-halving bit guess, one correction against the exact
     * residual, and subnormal pre-scaling.  The last bit is not proven
     * correctly rounded in every case. */
    if (isnan(value))
        return value;

    if (value < 0.0) /* includes -Infinity */
        return __builtin_nan("");

    if (value == 0.0 || isinf(value))
        return value;

    int scale = 0;

    if (value < 0x1p-1022) {
        /* Subnormal: scale into the normal range first. */
        value *= 0x1p54;
        scale = 27;
    }

    double guess = a64_from_bits((a64_bits(value) >> 1) + 0x1ff8000000000000ull);

    for (int i = 0; i < 5; ++i) {
        guess = 0.5 * (guess + value / guess);
    }

    /* Keep the neighbour with the smaller exact residual. */
    const double residual = fma(-guess, guess, value);
    if (residual > 0.0) {
        const double next = nextafter(guess, __builtin_inf());

        if (-fma(-next, next, value) < residual)
            guess = next;
    }
    else if (residual < 0.0) {
        const double previous = nextafter(guess, 0.0);

        if (fma(-previous, previous, value) < -residual)
            guess = previous;
    }

    return scale != 0 ? guess * 0x1p-27 : guess;
}

double frexp(double value, int* exponent) {
    double mantissa = 0.0;
    int    e        = 0;

    if (value == 0.0 || isnan(value) || isinf(value)) {
        if (exponent != NULL)
            *exponent = 0;

        return value;
    }

    a64_split(fabs(value), &mantissa, &e);

    if (exponent != NULL)
        *exponent = e;

    return copysign(mantissa, value);
}

double ldexp(double value, int exponent) {
    if (value == 0.0 || isnan(value) || isinf(value))
        return value;

    while (exponent > 1023) {
        value *= 0x1p1023;
        exponent -= 1023;

        if (isinf(value))
            return value;
    }

    while (exponent < -1022) {
        value *= 0x1p-1022;
        exponent += 1022;

        if (value == 0.0)
            return value;
    }

    return value * a64_from_bits((uint64_t) (exponent + 1023) << 52);
}

double scalbn(double value, int exponent) {
    return ldexp(value, exponent);
}

double scalbln(double value, long int exponent) {
    return ldexp(value, (int) exponent);
}

double modf(double value, double* integral) {
    double truncated = 0.0;

    if (isinf(value)) {
        if (integral != NULL)
            *integral = value;

        return copysign(0.0, value);
    }

    if (isnan(value)) {
        if (integral != NULL)
            *integral = value;

        return value;
    }

    truncated = a64_truncate(value);

    if (integral != NULL)
        *integral = truncated;

    return value - truncated;
}

int ilogb(double value) {
    double mantissa = 0.0;
    int    e        = 0;

    if (value == 0.0)
        return FP_ILOGB0;

    if (isnan(value))
        return FP_ILOGBNAN;

    if (isinf(value))
        return 2147483647;

    a64_split(fabs(value), &mantissa, &e);

    return e - 1;
}

double logb(double value) {
    if (value == 0.0)
        return -INFINITY;

    if (isinf(value))
        return INFINITY;

    if (isnan(value))
        return value;

    return (double) ilogb(value);
}

double fmod(double numerator, double denominator) {
    double remainder_value      = 0.0;
    double divisor              = 0.0;
    int    numerator_exponent   = 0;
    int    denominator_exponent = 0;
    int    shift                = 0;

    if (isnan(numerator) || isnan(denominator) || isinf(numerator) || denominator == 0.0)
        return NAN;

    if (isinf(denominator))
        return numerator;

    remainder_value = fabs(numerator);
    divisor         = fabs(denominator);

    if (remainder_value < divisor)
        return numerator;

    {
        double ignored = 0.0;

        a64_split(remainder_value, &ignored, &numerator_exponent);
        a64_split(divisor, &ignored, &denominator_exponent);
    }

    for (shift = numerator_exponent - denominator_exponent; shift >= 0; --shift) {
        const double scaled = ldexp(divisor, shift);

        if (remainder_value >= scaled)
            remainder_value -= scaled;
    }

    return copysign(remainder_value, numerator);
}

double remainder(double numerator, double denominator) {
    double result = 0.0;
    double half   = 0.0;

    if (isnan(numerator) || isnan(denominator) || isinf(numerator) || denominator == 0.0)
        return NAN;

    if (isinf(denominator))
        return numerator;

    result = fmod(numerator, denominator);
    half   = 0.5 * fabs(denominator);

    if (fabs(result) > half ||
        (fabs(result) == half && fmod(fabs(numerator) / fabs(denominator), 2.0) >= 1.0))
        result -= copysign(denominator, result);

    return result;
}

double remquo(double numerator, double denominator, int* quotient) {
    const double result = remainder(numerator, denominator);

    if (quotient != NULL) {
        const double ratio = (numerator - result) / denominator;
        const int    low   = (int) fmod(ratio, 8.0);

        *quotient = low < 0 ? low + 8 : low;
    }

    return result;
}

double hypot(double left, double right) {
    double ratio = 0.0;

    left  = fabs(left);
    right = fabs(right);

    if (isinf(left) || isinf(right))
        return INFINITY;

    if (isnan(left) || isnan(right))
        return NAN;

    if (left < right) {
        const double swap = left;

        left  = right;
        right = swap;
    }

    if (left == 0.0)
        return 0.0;

    ratio = right / left;

    return left * sqrt(1.0 + ratio * ratio);
}

double cbrt(double value) {
    double magnitude = 0.0;
    double guess     = 0.0;
    int    exponent  = 0;
    int    iteration = 0;

    magnitude = fabs(value);

    if (magnitude == 0.0 || isinf(magnitude) || isnan(magnitude))
        return value;

    /* Initial guess from the exponent, then Newton: r <- (2r + a/r^2) / 3. */
    a64_split(magnitude, &guess, &exponent);

    guess = a64_with_exponent(guess, exponent / 3);

    for (iteration = 0; iteration < 7; ++iteration) {
        guess = (2.0 * guess + magnitude / (guess * guess)) / 3.0;
    }

    return copysign(guess, value);
}

double exp(double value) {
    double k    = 0.0;
    int    ki   = 0;
    double r    = 0.0;
    double poly = 0.0;

    if (isnan(value))
        return value;

    if (value > 709.782712893383973)
        return INFINITY;

    if (value < -745.133219101941108)
        return 0.0;

    k  = rint(value * A64_INV_LN2);
    ki = (int) k;
    r  = a64_fma(-k, A64_LN2_HI, value);
    r  = a64_fma(-k, A64_LN2_LO, r);

    poly =
        1.0 +
        r * (1.0 +
             r * (0.5 +
                  r * (1.0 / 6.0 +
                       r * (1.0 / 24.0 +
                            r * (1.0 / 120.0 +
                                 r * (1.0 / 720.0 +
                                      r * (1.0 / 5040.0 +
                                           r * (1.0 / 40320.0 +
                                                r * (1.0 / 362880.0 +
                                                     r * (1.0 / 3628800.0 +
                                                          r * (1.0 / 39916800.0 +
                                                               r * (1.0 /
                                                                    479001600.0))))))))))));

    return ldexp(poly, ki);
}

double exp2(double value) {
    double k    = 0.0;
    int    ki   = 0;
    double f    = 0.0;
    double r    = 0.0;
    double poly = 0.0;

    if (isnan(value))
        return value;

    if (value > 1024.0)
        return INFINITY;

    if (value < -1075.0)
        return 0.0;

    k  = rint(value);
    ki = (int) k;
    f  = value - k;
    r  = f * A64_LN2_HI + f * A64_LN2_LO;

    poly =
        1.0 +
        r * (1.0 +
             r * (0.5 +
                  r * (1.0 / 6.0 +
                       r * (1.0 / 24.0 +
                            r * (1.0 / 120.0 +
                                 r * (1.0 / 720.0 +
                                      r * (1.0 / 5040.0 +
                                           r * (1.0 / 40320.0 +
                                                r * (1.0 / 362880.0 +
                                                     r * (1.0 / 3628800.0 +
                                                          r * (1.0 / 39916800.0 +
                                                               r * (1.0 /
                                                                    479001600.0))))))))))));

    return ldexp(poly, ki);
}

double expm1(double value) {
    double poly = 0.0;

    if (isnan(value))
        return value;

    if (value > 709.782712893383973)
        return INFINITY;

    if (value < -37.0)
        return -1.0;

    if (fabs(value) > 0.5)
        return exp(value) - 1.0;

    poly =
        value *
        (1.0 +
         value *
             (0.5 +
              value *
                  (1.0 / 6.0 +
                   value *
                       (1.0 / 24.0 +
                        value *
                            (1.0 / 120.0 +
                             value *
                                 (1.0 / 720.0 +
                                  value *
                                      (1.0 / 5040.0 +
                                       value *
                                           (1.0 / 40320.0 +
                                            value *
                                                (1.0 / 362880.0 +
                                                 value *
                                                     (1.0 / 3628800.0 +
                                                      value *
                                                          (1.0 / 39916800.0 +
                                                           value *
                                                               (1.0 / 479001600.0 +
                                                                value *
                                                                    (1.0 / 6227020800.0 +
                                                                     value *
                                                                         (1.0 /
                                                                          87178291200.0))))))))))))));

    return poly;

    return poly;
}

/* Natural log of a positive normal mantissa in [sqrt(1/2), sqrt(2)). */
static double a64_log_kernel(double mantissa) {
    const double s = (mantissa - 1.0) / (mantissa + 1.0);
    const double z = s * s;

    const double poly =
        1.0 + z * (1.0 / 3.0 +
                   z * (1.0 / 5.0 +
                        z * (1.0 / 7.0 +
                             z * (1.0 / 9.0 +
                                  z * (1.0 / 11.0 +
                                       z * (1.0 / 13.0 +
                                            z * (1.0 / 15.0 + z * (1.0 / 17.0))))))));

    return 2.0 * s * poly;
}

/* (mantissa, exponent) with value = m * 2^e, m in [sqrt(1/2), sqrt(2)). */
static void a64_normalize(double value, double* mantissa, int* exponent) {
    double m = 0.0;
    int    e = 0;

    a64_split(fabs(value), &m, &e);

    if (m < 0.70710678118654752440) {
        m *= 2.0;

        --e;
    }

    *mantissa = m;
    *exponent = e;
}

double log(double value) {
    double mantissa = 0.0;
    int    exponent = 0;
    double e        = 0.0;
    double lm       = 0.0;

    if (isnan(value) || value < 0.0)
        return NAN;

    if (value == 0.0)
        return -INFINITY;

    if (isinf(value))
        return value;

    a64_normalize(value, &mantissa, &exponent);

    e  = (double) exponent;
    lm = a64_log_kernel(mantissa);

    return a64_fma(e, A64_LN2_HI, a64_fma(e, A64_LN2_LO, lm));
}

double log2(double value) {
    double mantissa = 0.0;
    int    exponent = 0;

    if (isnan(value) || value < 0.0)
        return NAN;

    if (value == 0.0)
        return -INFINITY;

    if (isinf(value))
        return value;

    a64_normalize(value, &mantissa, &exponent);

    return (double) exponent + a64_log_kernel(mantissa) * A64_INV_LN2;
}

float log2f(float value) {
    return (float) log2((double) value);
}

/* This port has no native long-double math: the value is computed in double
   precision and widened, so log2l is only as exact as log2. */
long double log2l(long double value) {
    return (long double) log2((double) value);
}

double log10(double value) {
    double mantissa = 0.0;
    int    exponent = 0;

    if (isnan(value) || value < 0.0)
        return NAN;

    if (value == 0.0)
        return -INFINITY;

    if (isinf(value))
        return value;

    a64_normalize(value, &mantissa, &exponent);

    return (double) exponent * 0.30102999566398119521 +
           a64_log_kernel(mantissa) * 0.43429448190325182765;
}

double log1p(double value) {
    double s    = 0.0;
    double z    = 0.0;
    double poly = 0.0;

    if (isnan(value) || value < -1.0)
        return NAN;

    if (value == -1.0)
        return -INFINITY;

    if (isinf(value))
        return value;

    if (fabs(value) > 0.5)
        return log(1.0 + value);

    /* log(1+x) = 2*atanh(x/(2+x)); the argument stays tiny. */
    s = value / (2.0 + value);
    z = s * s;

    poly = 1.0 +
           z * (1.0 / 3.0 +
                z * (1.0 / 5.0 +
                     z * (1.0 / 7.0 +
                          z * (1.0 / 9.0 +
                               z * (1.0 / 11.0 +
                                    z * (1.0 / 13.0 +
                                         z * (1.0 / 15.0 +
                                              z * (1.0 / 17.0 +
                                                   z * (1.0 / 19.0 +
                                                        z * (1.0 / 21.0 +
                                                             z * (1.0 / 23.0 +
                                                                  z * (1.0 /
                                                                       25.0))))))))))));

    return 2.0 * s * poly;
}

double pow(double base, double exponent) {
    double magnitude = 0.0;
    double result    = 0.0;
    double factor    = 0.0;
    int    power     = 0;

    if (exponent == 0.0 || base == 1.0)
        return 1.0;

    if (isnan(base) || isnan(exponent))
        return NAN;

    if (isinf(exponent)) {
        magnitude = fabs(base);
        if (magnitude == 1.0)
            return 1.0;

        if (exponent > 0.0)
            return magnitude > 1.0 ? INFINITY : 0.0;

        return magnitude > 1.0 ? 0.0 : INFINITY;
    }

    if (isinf(base))
        return exponent > 0.0 ? INFINITY : 0.0;

    if (base == 0.0) {
        if (exponent < 0.0)
            return INFINITY;

        return exponent > 0.0 ? 0.0 : 1.0;
    }

    if (base < 0.0) {
        const int integral = exponent == a64_truncate(exponent);
        if (!integral)
            return NAN;

        magnitude = exp(exponent * log(-base));

        /* Odd integers keep the sign. */
        return fmod(fabs(exponent), 2.0) == 1.0 ? -magnitude : magnitude;
    }

    if (exponent == a64_truncate(exponent) && fabs(exponent) <= 64.0) {
        /* Small integer exponents: exact repeated squaring. */
        result = 1.0;
        factor = base;
        power  = (int) fabs(exponent);

        while (power != 0) {
            if (power & 1)
                result *= factor;

            factor *= factor;
            power >>= 1;
        }

        return exponent < 0.0 ? 1.0 / result : result;
    }

    return exp(exponent * log(base));
}

double sin(double value) {
    int    quadrant = 0;
    double reduced  = 0.0;

    if (!isfinite(value))
        return isnan(value) ? value : NAN;

    reduced = a64_reduce_pi_2(value, &quadrant);

    switch (quadrant) {
    case 0:
        return a64_sin_kernel(reduced);
    case 1:
        return a64_cos_kernel(reduced);
    case 2:
        return -a64_sin_kernel(reduced);
    default:
        return -a64_cos_kernel(reduced);
    }
}

double cos(double value) {
    int    quadrant = 0;
    double reduced  = 0.0;

    if (!isfinite(value))
        return isnan(value) ? value : NAN;

    reduced = a64_reduce_pi_2(value, &quadrant);

    switch (quadrant) {
    case 0:
        return a64_cos_kernel(reduced);
    case 1:
        return -a64_sin_kernel(reduced);
    case 2:
        return -a64_cos_kernel(reduced);
    default:
        return a64_sin_kernel(reduced);
    }
}

double tan(double value) {
    int    quadrant = 0;
    double reduced  = 0.0;
    double sine     = 0.0;
    double cosine   = 0.0;

    if (!isfinite(value))
        return isnan(value) ? value : NAN;

    reduced = a64_reduce_pi_2(value, &quadrant);
    sine    = (quadrant & 1) != 0 ? a64_cos_kernel(reduced) : a64_sin_kernel(reduced);
    cosine  = (quadrant & 1) != 0 ? a64_sin_kernel(reduced) : a64_cos_kernel(reduced);

    if ((quadrant & 1) != 0)
        return -sine / cosine;

    return sine / cosine;
}

double atan(double value) {
    double magnitude = 0.0;
    double x         = 0.0;
    double z         = 0.0;
    double poly      = 0.0;
    double result    = 0.0;

    if (isnan(value))
        return value;

    magnitude = fabs(value);

    if (isinf(magnitude))
        return copysign(A64_PI_2, value);

    x = magnitude;
    if (x > 1.0)
        x = 1.0 / x;

    /* Two half-angle steps bring |x| below tan(pi/16) ~ 0.2. */
    x = x / (1.0 + sqrt(1.0 + x * x));
    x = x / (1.0 + sqrt(1.0 + x * x));

    z = x * x;
    poly =
        x *
        (1.0 +
         z * (-1.0 / 3.0 +
              z * (1.0 / 5.0 +
                   z * (-1.0 / 7.0 +
                        z * (1.0 / 9.0 +
                             z * (-1.0 / 11.0 +
                                  z * (1.0 / 13.0 +
                                       z * (-1.0 / 15.0 +
                                            z * (1.0 / 17.0 +
                                                 z * (-1.0 / 19.0 +
                                                      z * (1.0 / 21.0 +
                                                           z * (-1.0 / 23.0))))))))))));

    result = 4.0 * poly;

    if (magnitude > 1.0)
        result = A64_PI_2 - result;

    return copysign(result, value);
}

double asin(double value) {
    double magnitude = 0.0;

    if (isnan(value))
        return value;

    if (value == 0.0)
        return value;

    magnitude = fabs(value);
    if (magnitude > 0.5)
        return copysign(A64_PI_2 - 2.0 * asin(sqrt((1.0 - magnitude) * 0.5)), value);

    return atan(value / sqrt((1.0 - value) * (1.0 + value)));
}

double acos(double value) {
    if (isnan(value))
        return value;

    if (value > 1.0 || value < -1.0)
        return NAN;

    return atan2(sqrt((1.0 - value) * (1.0 + value)), value);
}

double atan2(double y, double x) {
    double angle = 0.0;

    if (isnan(x) || isnan(y))
        return x + y;

    if (x == 0.0 && y == 0.0)
        return copysign(0.0, x);

    angle = atan(y / x);

    if (x > 0.0)
        return angle;

    if (x < 0.0)
        return y >= 0.0 ? angle + A64_PI : angle - A64_PI;

    /* x is zero: the angle is on the y axis. */
    return copysign(A64_PI_2, y);
}

double sinh(double value) {
    double t      = 0.0;
    double result = 0.0;

    if (isnan(value) || isinf(value))
        return value;

    if (fabs(value) < 0.5) {
        t      = expm1(fabs(value));
        result = 0.5 * (t + t / (t + 1.0));
    }
    else {
        t      = exp(fabs(value));
        result = 0.5 * (t - 1.0 / t);
    }

    return copysign(result, value);
}

double cosh(double value) {
    double t = 0.0;

    if (isnan(value))
        return value;

    if (isinf(value))
        return INFINITY;

    t = exp(fabs(value));

    return 0.5 * (t + 1.0 / t);
}

double tanh(double value) {
    double t = 0.0;

    if (isnan(value))
        return value;

    if (isinf(value))
        return copysign(1.0, value);

    t = expm1(2.0 * fabs(value));

    return copysign(t / (t + 2.0), value);
}

double asinh(double value) {
    double magnitude = 0.0;
    double result    = 0.0;

    if (isnan(value) || isinf(value) || value == 0.0)
        return value;

    magnitude = fabs(value);
    result    = magnitude > 1e150 ? log(magnitude) + A64_LN2
                                  : log(magnitude + hypot(magnitude, 1.0));

    return copysign(result, value);
}

double acosh(double value) {
    if (isnan(value))
        return value;

    if (value < 1.0)
        return NAN;

    if (isinf(value))
        return value;

    if (value > 1e150)
        return log(value) + A64_LN2;

    return log(value + sqrt((value - 1.0) * (value + 1.0)));
}

double atanh(double value) {
    double magnitude = 0.0;

    if (isnan(value))
        return value;

    magnitude = fabs(value);
    if (magnitude > 1.0)
        return NAN;

    if (magnitude == 1.0)
        return copysign(INFINITY, value);

    return copysign(0.5 * log1p(2.0 * magnitude / (1.0 - magnitude)), value);
}

double erf(double value) {
    double magnitude = 0.0;
    double z         = 0.0;
    double term      = 0.0;
    double sum       = 0.0;
    int    index     = 0;

    if (isnan(value))
        return value;

    magnitude = fabs(value);

    if (isinf(magnitude))
        return copysign(1.0, value);

    if (magnitude < 2.0) {
        z    = value * value;
        term = value;
        sum  = value;

        for (index = 1; index < 48; ++index) {
            term *= -z / (double) index;
            sum += term / (double) (2 * index + 1);
        }

        return 2.0 * A64_INV_SQRT_PI * sum;
    }

    return copysign(1.0 - erfc(magnitude), value);
}

double erfc(double value) {
    const double tiny  = 1e-300;
    double       f     = 0.0;
    double       c     = 0.0;
    double       d     = 0.0;
    int          index = 0;

    if (isnan(value))
        return value;

    if (value < 0.0)
        return 2.0 - erfc(-value);

    if (isinf(value))
        return 0.0;

    if (value < 2.0)
        return 1.0 - erf(value);

    /* Continued fraction:
     * erfc(x) = exp(-x^2)/sqrt(pi) / (x + 1/2/(x + 1/(x + 3/2/(x + ...)))) */
    f = value;
    c = value;
    d = 0.0;

    for (index = 1; index < 200; ++index) {
        const double a     = 0.5 * (double) index;
        double       delta = 0.0;

        d = value + a * d;
        d = d == 0.0 ? tiny : 1.0 / d;

        c = value + a / c;
        c = c == 0.0 ? tiny : c;

        delta = c * d;
        f *= delta;

        if (fabs(delta - 1.0) < 1e-17)
            break;
    }

    return exp(-value * value) * A64_INV_SQRT_PI / f;
}

double lgamma(double value) {
    static const double coefficients[9] = {
        0.99999999999980993,  676.5203681218851,     -1259.1392167224028,
        771.32342877765313,   -176.61502916214059,   12.507343278686905,
        -0.13857109526572012, 9.9843695780195716e-6, 1.5056327351493116e-7};

    double z     = 0.0;
    double a     = 0.0;
    double t     = 0.0;
    int    index = 0;

    if (isnan(value))
        return value;

    if (isinf(value))
        return INFINITY;

    if (value == 0.0 || (value < 0.0 && a64_truncate(value) == value))
        return INFINITY;

    if (value < 0.5)
        return log(A64_PI / fabs(sin(A64_PI * value))) - lgamma(1.0 - value);

    /* Lanczos, g = 7, n = 9. */
    z = value - 1.0;
    a = coefficients[0];

    for (index = 1; index < 9; ++index) {
        a += coefficients[index] / (z + (double) index);
    }

    t = z + 7.5;

    return 0.5 * log(2.0 * A64_PI) + (z + 0.5) * log(t) - t + log(a);
}

double tgamma(double value) {
    double sine = 0.0;

    if (isnan(value))
        return value;

    if (isinf(value))
        return value > 0.0 ? INFINITY : NAN;

    if (value == 0.0 || (value < 0.0 && a64_truncate(value) == value))
        return copysign(INFINITY, value);

    if (value < 0.0) {
        /* Reflection: Gamma(x) = pi / (sin(pi x) * Gamma(1 - x)). */
        sine = sin(A64_PI * value);

        return A64_PI / (sine * tgamma(1.0 - value));
    }

    return exp(lgamma(value));
}

/* Single-precision entry points: the same algorithms in double, then one
 * rounding to float.  fma stays per-arch (it needs a fused multiply-add). */
float acosf(float value) {
    return (float) acos((double) value);
}

float acoshf(float value) {
    return (float) acosh((double) value);
}

float asinf(float value) {
    return (float) asin((double) value);
}

float asinhf(float value) {
    return (float) asinh((double) value);
}

float atanf(float value) {
    return (float) atan((double) value);
}

float atanhf(float value) {
    return (float) atanh((double) value);
}

float cbrtf(float value) {
    return (float) cbrt((double) value);
}

float ceilf(float value) {
    return (float) ceil((double) value);
}

float cosf(float value) {
    return (float) cos((double) value);
}

float coshf(float value) {
    return (float) cosh((double) value);
}

float erff(float value) {
    return (float) erf((double) value);
}

float erfcf(float value) {
    return (float) erfc((double) value);
}

float expf(float value) {
    return (float) exp((double) value);
}

float exp2f(float value) {
    return (float) exp2((double) value);
}

float expm1f(float value) {
    return (float) expm1((double) value);
}

float fabsf(float value) {
    return (float) fabs((double) value);
}

float floorf(float value) {
    return (float) floor((double) value);
}

float logf(float value) {
    return (float) log((double) value);
}

float log10f(float value) {
    return (float) log10((double) value);
}

float log1pf(float value) {
    return (float) log1p((double) value);
}

float logbf(float value) {
    return (float) logb((double) value);
}

float rintf(float value) {
    return (float) rint((double) value);
}

float roundf(float value) {
    return (float) round((double) value);
}

float sinf(float value) {
    return (float) sin((double) value);
}

float sinhf(float value) {
    return (float) sinh((double) value);
}

float sqrtf(float value) {
    return (float) sqrt((double) value);
}

float tanf(float value) {
    return (float) tan((double) value);
}

float tanhf(float value) {
    return (float) tanh((double) value);
}

float tgammaf(float value) {
    return (float) tgamma((double) value);
}

float truncf(float value) {
    return (float) trunc((double) value);
}

float lgammaf(float value) {
    return (float) lgamma((double) value);
}

float nearbyintf(float value) {
    return (float) nearbyint((double) value);
}

float atan2f(float x, float y) {
    return (float) atan2((double) x, (double) y);
}

float copysignf(float x, float y) {
    return (float) copysign((double) x, (double) y);
}

float fdimf(float x, float y) {
    return (float) fdim((double) x, (double) y);
}

float fmaxf(float x, float y) {
    return (float) fmax((double) x, (double) y);
}

float fminf(float x, float y) {
    return (float) fmin((double) x, (double) y);
}

float fmodf(float x, float y) {
    return (float) fmod((double) x, (double) y);
}

float hypotf(float x, float y) {
    return (float) hypot((double) x, (double) y);
}

float nextafterf(float x, float y) {
    return (float) nextafter((double) x, (double) y);
}

float powf(float x, float y) {
    return (float) pow((double) x, (double) y);
}

float remainderf(float x, float y) {
    return (float) remainder((double) x, (double) y);
}

float remquof(float x, float y, int* quotient) {
    return (float) remquo((double) x, (double) y, quotient);
}

float frexpf(float value, int* exponent) {
    return (float) frexp((double) value, exponent);
}

float ldexpf(float value, int exponent) {
    return (float) ldexp((double) value, exponent);
}

float modff(float value, float* integral) {
    double      whole    = 0.0;
    const float fraction = (float) modf((double) value, &whole);

    *integral = (float) whole;

    return fraction;
}

float scalbnf(float value, int exponent) {
    return (float) scalbn((double) value, exponent);
}

float scalblnf(float value, long exponent) {
    return (float) scalbln((double) value, exponent);
}

int ilogbf(float value) {
    return ilogb((double) value);
}

long lroundf(float value) {
    return lround((double) value);
}

long long llroundf(float value) {
    return llround((double) value);
}

/* Long double entry points.  The format-independent ones are implemented
 * directly; everything else evaluates the double algorithm, so its precision
 * is that of double.  A quad-precision slice can replace the wrappers per
 * arch using that port's long double runtime.  fmal stays per-arch like fma. */
long double fabsl(long double value) {
    if (value == 0.0L)
        return 0.0L;

    if (isnan(value))
        return signbit(value) ? -value : value;

    return value < 0.0L ? -value : value;
}

long double copysignl(long double x, long double y) {
    return signbit(y) ? -fabsl(x) : fabsl(x);
}

long double fmaxl(long double x, long double y) {
    if (isnan(x))
        return y;

    if (isnan(y))
        return x;

    if (x == y)
        return signbit(x) ? y : x;

    return x > y ? x : y;
}

long double fminl(long double x, long double y) {
    if (isnan(x))
        return y;

    if (isnan(y))
        return x;

    if (x == y)
        return signbit(x) ? x : y;

    return x < y ? x : y;
}

long double ceill(long double value) {
    return (long double) ceil((double) value);
}

long double cosl(long double value) {
    return (long double) cos((double) value);
}

long double expl(long double value) {
    return (long double) exp((double) value);
}

long double floorl(long double value) {
    return (long double) floor((double) value);
}

long double fmodl(long double x, long double y) {
    return (long double) fmod((double) x, (double) y);
}

long double frexpl(long double value, int* exponent) {
    return (long double) frexp((double) value, exponent);
}

long double ldexpl(long double value, int exponent) {
    return (long double) ldexp((double) value, exponent);
}

long long llroundl(long double value) {
    return llround((double) value);
}

long double logl(long double value) {
    return (long double) log((double) value);
}

long lroundl(long double value) {
    return lround((double) value);
}

long double modfl(long double value, long double* integral) {
    double            whole    = 0.0;
    const long double fraction = (long double) modf((double) value, &whole);

    *integral = (long double) whole;

    return fraction;
}

long double powl(long double x, long double y) {
    return (long double) pow((double) x, (double) y);
}

long double roundl(long double value) {
    return (long double) round((double) value);
}

long double sinl(long double value) {
    return (long double) sin((double) value);
}

long double sqrtl(long double value) {
    return (long double) sqrt((double) value);
}

long double tanl(long double value) {
    return (long double) tan((double) value);
}

long double truncl(long double value) {
    return (long double) trunc((double) value);
}
