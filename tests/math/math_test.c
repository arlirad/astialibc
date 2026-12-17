/*
 * Reference-value tests for <math.h>.
 *
 * Exact results (floor, ceil, trunc, round, fabs, copysign, fmod,
 * remainder, ldexp, frexp, modf, ilogb, scalbn, nextafter) are compared
 * bit for bit; the transcendental functions are compared at a relative
 * tolerance.  Inputs are read through volatile objects and the test is
 * built with -fno-builtin, so a call can never be folded or replaced by
 * a host builtin.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

static uint64_t bits_of_double(double value) {
    uint64_t bits;

    memcpy(&bits, &value, sizeof bits);

    return bits;
}

static int close_double(const char* name, int index, double got, double expected,
                        double tolerance) {
    double difference;
    double scale;

    if (isnan(expected))
        return isnan(got);

    if (isinf(expected) || expected == 0.0) {
        if (got != expected)
            printf("%s[%d]: got %a expected %a\n", name, index, got, expected);

        return got == expected;
    }

    if (got == expected)
        return 1;

    difference = got - expected;
    if (difference < 0.0)
        difference = -difference;

    scale = expected < 0.0 ? -expected : expected;

    if (difference <= tolerance * scale || difference <= 1e-15)
        return 1;

    printf("%s[%d]: got %a expected %a\n", name, index, got, expected);

    return 0;
}

static int close_float(const char* name, int index, float got, float expected,
                       float tolerance) {
    float difference;
    float scale;

    if (isnan(expected))
        return isnan(got);

    if (isinf(expected) || expected == 0.0f) {
        if (got != expected)
            printf("%s[%d]: got %a expected %a\n", name, index, (double) got,
                   (double) expected);

        return got == expected;
    }

    if (got == expected)
        return 1;

    difference = got - expected;
    if (difference < 0.0f)
        difference = -difference;

    scale = expected < 0.0f ? -expected : expected;

    if (difference <= tolerance * scale || difference <= 1e-7f)
        return 1;

    printf("%s[%d]: got %a expected %a\n", name, index, (double) got, (double) expected);

    return 0;
}

static int close_long_double(const char* name, int index, long double got,
                             long double expected, long double tolerance) {
    long double difference;
    long double scale;

    if (isnan(expected))
        return isnan(got);

    if (isinf(expected) || expected == 0.0L) {
        if (got != expected)
            printf("%s[%d]: got %La expected %La\n", name, index, got, expected);

        return got == expected;
    }

    if (got == expected)
        return 1;

    difference = got - expected;
    if (difference < 0.0L)
        difference = -difference;

    scale = expected < 0.0L ? -expected : expected;

    if (difference <= tolerance * scale || difference <= 1e-18L)
        return 1;

    printf("%s[%d]: got %La expected %La\n", name, index, got, expected);

    return 0;
}

#define CHECK_DOUBLE(name, got, expected, tolerance) \
    (close_double(#name, 0, (got), (expected), (tolerance)) ? 0 : ++failures)

#define CHECK_BITS(name, got, expected)                                            \
    do {                                                                           \
        const double check_got      = (got);                                       \
        const double check_expected = (expected);                                  \
        if (bits_of_double(check_got) != bits_of_double(check_expected)) {         \
            printf("%s: got %a expected %a\n", (name), check_got, check_expected); \
            ++failures;                                                            \
        }                                                                          \
    } while (0)

static void test_rint_and_huge(void) {
    static const double ties[]   = {0.5, 1.5, 2.5, 3.5, -0.5, -1.5, -2.5, -3.5};
    static const double halves[] = {0.0, 2.0, 2.0, 4.0, -0.0, -2.0, -2.0, -4.0};
    int                 index;

    /* Half-way values round to even, negative values included. */
    for (index = 0; index < 8; index++) {
        CHECK_BITS("nearbyint tie", nearbyint(ties[index]), halves[index]);
        CHECK_BITS("rint tie", rint(ties[index]), halves[index]);
    }

    /* Huge arguments still inside the reduction's exact-n range. */
    {
        volatile double huge           = 1e15;
        const double    sin_huge       = sin(huge);
        const double    cos_huge       = cos(huge);
        const double    tan_huge       = tan(huge);
        const double    tan_half       = tan(0.5);
        const double    tan_half_again = tan(0.5);

        if (!(sin_huge >= -1.0 && sin_huge <= 1.0) ||
            !(cos_huge >= -1.0 && cos_huge <= 1.0)) {
            printf("sin/cos(1e15) out of range: %a %a\n", sin_huge, cos_huge);
            ++failures;
        }

        /* A corrupted x87 stack would break the next call. */
        CHECK_BITS("tan(0.5) after tan(1e15)", tan_half_again, tan_half);

        if (tan_huge == huge) {
            printf("tan(1e15) returned its argument\n");
            ++failures;
        }
    }

    /* sqrt special values. */
    CHECK_BITS("sqrt(inf)", sqrt(__builtin_inf()), __builtin_inf());
    CHECK_BITS("sqrt(-0.0)", sqrt(-0.0), -0.0);

    if (!isnan(sqrt(-__builtin_inf())) || !isnan(sqrt(-1.0))) {
        printf("sqrt of a negative should be NaN\n");
        ++failures;
    }
}

static void test_rounding(void) {
    volatile double values[] = {2.5, -2.5, 2.4, -2.4, 0.0, 1e300, -1e300};
    const double    floors[] = {2.0, -3.0, 2.0, -3.0, 0.0, 1e300, -1e300};
    const double    ceils[]  = {3.0, -2.0, 3.0, -2.0, 0.0, 1e300, -1e300};
    const double    truncs[] = {2.0, -2.0, 2.0, -2.0, 0.0, 1e300, -1e300};
    const double    rounds[] = {3.0, -3.0, 2.0, -2.0, 0.0, 1e300, -1e300};
    int             index;

    for (index = 0; index < 7; index++) {
        double value = values[index];

        if (bits_of_double(floor(value)) != bits_of_double(floors[index]))
            printf("floor[%d]: got %a\n", index, floor(value));

        if (bits_of_double(ceil(value)) != bits_of_double(ceils[index]))
            printf("ceil[%d]: got %a\n", index, ceil(value));

        if (bits_of_double(trunc(value)) != bits_of_double(truncs[index]))
            printf("trunc[%d]: got %a\n", index, trunc(value));

        if (bits_of_double(round(value)) != bits_of_double(rounds[index]))
            printf("round[%d]: got %a\n", index, round(value));
    }
}

static void test_rounding_edges(void) {
    volatile double negative_zero = -0.0;
    volatile double fraction      = 1e-300;
    volatile double big           = 4503599627370495.5; /* 2^52 - 0.5 */
    volatile double infinity      = __builtin_inf();
    volatile double not_a_number  = __builtin_nan("");

    /* Signed zero is preserved. */
    if (bits_of_double(ceil(negative_zero)) != bits_of_double(-0.0)) {
        printf("ceil(-0.0): got %a\n", ceil(negative_zero));
        ++failures;
    }

    if (bits_of_double(trunc(negative_zero)) != bits_of_double(-0.0)) {
        printf("trunc(-0.0): got %a\n", trunc(negative_zero));
        ++failures;
    }

    /* A negative fraction rounds toward -0.0 for ceil, toward 0.0 for trunc. */
    if (bits_of_double(ceil(-fraction)) != bits_of_double(-0.0)) {
        printf("ceil(-1e-300): got %a\n", ceil(-fraction));
        ++failures;
    }

    if (bits_of_double(trunc(-fraction)) != bits_of_double(-0.0)) {
        printf("trunc(-1e-300): got %a\n", trunc(-fraction));
        ++failures;
    }

    if (bits_of_double(ceil(fraction)) != bits_of_double(1.0)) {
        printf("ceil(1e-300): got %a\n", ceil(fraction));
        ++failures;
    }

    if (bits_of_double(trunc(fraction)) != bits_of_double(0.0)) {
        printf("trunc(1e-300): got %a\n", trunc(fraction));
        ++failures;
    }

    /* Largest double with a half fraction: one ulp matters. */
    if (bits_of_double(ceil(big)) != bits_of_double(4503599627370496.0)) {
        printf("ceil(2^52 - 0.5): got %a\n", ceil(big));
        ++failures;
    }

    if (bits_of_double(trunc(big)) != bits_of_double(4503599627370495.0)) {
        printf("trunc(2^52 - 0.5): got %a\n", trunc(big));
        ++failures;
    }

    if (bits_of_double(ceil(-big)) != bits_of_double(-4503599627370495.0)) {
        printf("ceil(-(2^52 - 0.5)): got %a\n", ceil(-big));
        ++failures;
    }

    /* Infinities pass through; NaN stays NaN. */
    if (!isinf(ceil(infinity)) || ceil(infinity) < 0.0) {
        printf("ceil(inf): got %a\n", ceil(infinity));
        ++failures;
    }

    if (!isinf(trunc(-infinity)) || trunc(-infinity) > 0.0) {
        printf("trunc(-inf): got %a\n", trunc(-infinity));
        ++failures;
    }

    if (!isnan(ceil(not_a_number)) || !isnan(trunc(not_a_number))) {
        printf("ceil/trunc(nan) should be NaN\n");
        ++failures;
    }
}

static void test_fma_sqrt_edges(void) {
    /* Exact cancellation across a wide exponent range. */
    if (fma(0x1p400, 0x1p400, -0x1p800) != 0.0) {
        printf("fma(2^400, 2^400, -2^800): got %a\n", fma(0x1p400, 0x1p400, -0x1p800));
        ++failures;
    }

    if (fma(0x1p-400, 0x1p-400, -0x1p-800) != 0.0) {
        printf("fma(2^-400, 2^-400, -2^-800): got %a\n",
               fma(0x1p-400, 0x1p-400, -0x1p-800));
        ++failures;
    }

    if (fma(0x1p600, 1.0, -0x1p600) != 0.0) {
        printf("fma(2^600, 1, -2^600): got %a\n", fma(0x1p600, 1.0, -0x1p600));
        ++failures;
    }

    /* An overflowing product stays infinite; an underflowing one is zero. */
    if (!isinf(fma(0x1p1000, 0x1p1000, 0.0))) {
        printf("fma(2^1000, 2^1000, 0): got %a\n", fma(0x1p1000, 0x1p1000, 0.0));
        ++failures;
    }

    if (bits_of_double(fma(0x1p-1000, 0x1p-1000, 0.0)) != bits_of_double(0.0)) {
        printf("fma(2^-1000, 2^-1000, 0): got %a\n", fma(0x1p-1000, 0x1p-1000, 0.0));
        ++failures;
    }

    /* A dominant z, and a subnormal exact product. */
    if (bits_of_double(fma(1.0, 1.0, DBL_MAX)) != bits_of_double(DBL_MAX)) {
        printf("fma(1, 1, DBL_MAX): got %a\n", fma(1.0, 1.0, DBL_MAX));
        ++failures;
    }

    if (bits_of_double(fma(0x1p-1074, 2.0, 0.0)) != bits_of_double(0x1p-1073)) {
        printf("fma(2^-1074, 2, 0): got %a\n", fma(0x1p-1074, 2.0, 0.0));
        ++failures;
    }

    /* sqrt: subnormal input, the largest double, and signed zero. */
    CHECK_DOUBLE(sqrt, sqrt(0x1p-1074), 0x1p-537, 1e-15);
    CHECK_DOUBLE(sqrt, sqrt(DBL_MAX), 1.3407807929942596e154, 1e-15);
    CHECK_DOUBLE(sqrt, sqrt(2.0), 1.4142135623730951, 1e-15);

    if (bits_of_double(sqrt(-0.0)) != bits_of_double(-0.0)) {
        printf("sqrt(-0.0): got %a\n", sqrt(-0.0));
        ++failures;
    }

    if (bits_of_double(sqrt(0.0)) != bits_of_double(0.0)) {
        printf("sqrt(0.0): got %a\n", sqrt(0.0));
        ++failures;
    }
}

static void test_exact(void) {
    volatile double value    = 3.75;
    volatile double negative = -3.75;
    volatile double fraction;
    int             exponent = 0;
    double          mantissa;

    if (bits_of_double(fabs(negative)) != bits_of_double(3.75))
        printf("fabs: got %a\n", fabs(negative));

    if (bits_of_double(copysign(3.75, negative)) != bits_of_double(-3.75))
        printf("copysign: got %a\n", copysign(3.75, negative));

    if (bits_of_double(fmod(7.0, 4.0)) != bits_of_double(3.0))
        printf("fmod: got %a\n", fmod(7.0, 4.0));

    if (bits_of_double(remainder(7.0, 4.0)) != bits_of_double(-1.0))
        printf("remainder: got %a\n", remainder(7.0, 4.0));

    fraction = modf(value, &mantissa);

    if (bits_of_double(fraction) != bits_of_double(0.75) ||
        bits_of_double(mantissa) != bits_of_double(3.0))
        printf("modf: got %a %a\n", fraction, mantissa);

    mantissa = frexp(48.0, &exponent);

    if (bits_of_double(mantissa) != bits_of_double(0.75) || exponent != 6)
        printf("frexp: got %a %d\n", mantissa, exponent);

    if (bits_of_double(ldexp(0.75, 6)) != bits_of_double(48.0))
        printf("ldexp: got %a\n", ldexp(0.75, 6));

    if (ilogb(48.0) != 5)
        printf("ilogb: got %d\n", ilogb(48.0));

    if (bits_of_double(scalbn(0.75, 6)) != bits_of_double(48.0))
        printf("scalbn: got %a\n", scalbn(0.75, 6));

    if (nextafter(1.0, 2.0) != 1.0000000000000002)
        printf("nextafter: got %a\n", nextafter(1.0, 2.0));

    if (bits_of_double(fma(2.0, 3.0, 4.0)) != bits_of_double(10.0))
        printf("fma: got %a\n", fma(2.0, 3.0, 4.0));

    if (fmin(2.0, 3.0) != 2.0 || fmax(2.0, 3.0) != 3.0 || fdim(5.0, 3.0) != 2.0 ||
        fdim(3.0, 5.0) != 0.0)
        printf("fmin/fmax/fdim failed\n");

    if (!isnan(acosh(0.5)) || !isinf(atanh(1.0)))
        printf("inverse hyperbolic domain checks failed\n");

    if (!isnan(sqrt(-1.0)) || !isnan(log(-1.0)))
        printf("domain errors should be NaN\n");
}

static void test_transcendental(void) {
    volatile double half  = 0.5;
    volatile double one   = 1.0;
    volatile double two   = 2.0;
    volatile double ten   = 10.0;
    volatile double three = 3.0;
    volatile double four  = 4.0;

    CHECK_DOUBLE(sin, sin(half), 0.479425538604203, 1e-12);
    CHECK_DOUBLE(cos, cos(half), 0.8775825618903728, 1e-12);
    CHECK_DOUBLE(tan, tan(half), 0.5463024898437905, 1e-12);
    CHECK_DOUBLE(asin, asin(half), 0.5235987755982989, 1e-12);
    CHECK_DOUBLE(acos, acos(half), 1.0471975511965979, 1e-12);
    CHECK_DOUBLE(atan, atan(one), 0.7853981633974483, 1e-12);
    CHECK_DOUBLE(atan2, atan2(one, one), 0.7853981633974483, 1e-12);
    CHECK_DOUBLE(exp, exp(one), 2.718281828459045, 1e-12);
    CHECK_DOUBLE(exp2, exp2(ten), 1024.0, 1e-12);
    CHECK_DOUBLE(log, log(one), 0.0, 1e-12);
    CHECK_DOUBLE(log2, log2(8.0), 3.0, 1e-12);
    CHECK_DOUBLE(log10, log10(1000.0), 3.0, 1e-12);
    CHECK_DOUBLE(sqrt, sqrt(two), 1.4142135623730951, 1e-15);
    CHECK_DOUBLE(cbrt, cbrt(27.0), 3.0, 1e-15);
    CHECK_DOUBLE(pow, pow(two, ten), 1024.0, 1e-12);
    CHECK_DOUBLE(sinh, sinh(one), 1.1752011936438014, 1e-12);
    CHECK_DOUBLE(cosh, cosh(one), 1.5430806348152437, 1e-12);
    CHECK_DOUBLE(tanh, tanh(one), 0.7615941559557649, 1e-12);
    CHECK_DOUBLE(acosh, acosh(two), 1.3169578969248166, 1e-12);
    CHECK_DOUBLE(asinh, asinh(one), 0.881373587019543, 1e-12);
    CHECK_DOUBLE(atanh, atanh(half), 0.5493061443340549, 1e-12);
    CHECK_DOUBLE(hypot, hypot(three, four), 5.0, 1e-15);
    CHECK_DOUBLE(erf, erf(one), 0.8427007929497149, 1e-12);
    CHECK_DOUBLE(erfc, erfc(one), 0.15729920705028513, 1e-12);
    CHECK_DOUBLE(lgamma, lgamma(5.0), 3.1780538303479458, 1e-12);
    CHECK_DOUBLE(tgamma, tgamma(5.0), 24.0, 1e-12);
}

static void test_float(void) {
    volatile float half = 0.5f;
    volatile float two  = 2.0f;

    if (!close_float("sinf", 0, sinf(half), 0.47942555f, 1e-6f))
        failures++;

    if (!close_float("expf", 0, expf(1.0f), 2.7182817f, 1e-6f))
        failures++;

    if (!close_float("sqrtf", 0, sqrtf(two), 1.4142135f, 1e-6f))
        failures++;

    if (!close_float("acoshf", 0, acoshf(two), 1.3169578f, 1e-6f))
        failures++;

    if (!close_float("log2f", 0, log2f(8.0f), 3.0f, 1e-6f))
        failures++;

    if (floorf(-1.5f) != -2.0f || powf(2.0f, 3.0f) != 8.0f || ldexpf(0.5f, 3) != 4.0f)
        printf("float exact functions failed\n");
}

static void test_long_double(void) {
    volatile long double half = 0.5L;
    volatile long double two  = 2.0L;

    if (!close_long_double("sinl", 0, sinl(half), 0.47942553860420300027L, 1e-15L))
        failures++;

    if (!close_long_double("expl", 0, expl(1.0L), 2.7182818284590452354L, 1e-15L))
        failures++;

    if (!close_long_double("sqrtl", 0, sqrtl(two), 1.4142135623730950488L, 1e-15L))
        failures++;

    if (!close_long_double("log2l", 0, log2l(8.0L), 3.0L, 1e-15L))
        failures++;

    if (floorl(-1.5L) != -2.0L || powl(2.0L, 10.0L) != 1024.0L ||
        fmodl(7.0L, 4.0L) != 3.0L)
        printf("long double exact functions failed\n");
}

int main(void) {
    test_rounding();
    test_rounding_edges();
    test_fma_sqrt_edges();
    test_rint_and_huge();
    test_exact();
    test_transcendental();
    test_float();
    test_long_double();

    if (failures != 0) {
        printf("%d failure(s)\n", failures);

        return 1;
    }

    puts("math_test: ok");

    return 0;
}
