#include <math.h>
#include <stdint.h>

/*
 * Every exported function here is a real implementation.  Clang lowers the
 * __builtin_floor/sqrt/sin/... forms to calls to libm on a baseline x86-64
 * (SSE2 has no roundsd and there is no hardware sine), and inside libc.so
 * such a call resolves through the PLT back to the definition below it --
 * an infinite recursion.  The building blocks are therefore bit
 * manipulation and x87 instructions (fsqrt, fsin, fpatan, fyl2x, f2xm1,
 * fprem, frndint); i686 builds run with SSE disabled, so no SSE2 is used.
 */

typedef union {
    double   value;
    uint64_t bits;
} double_shape;

typedef union {
    float    value;
    uint32_t bits;
} float_shape;

typedef struct {
    unsigned char bytes[16];
} long_double_bytes;

#define DOUBLE_SIGN_BIT 0x8000000000000000ULL
#define DOUBLE_EXP_MASK 0x7ff0000000000000ULL
#define DOUBLE_MANTISSA 0x000fffffffffffffULL
#define FLOAT_SIGN_BIT 0x80000000U
#define FLOAT_EXP_MASK 0x7f800000U
#define FLOAT_MANTISSA 0x007fffffU

#define MATH_FP_ILOGB0 (-2147483647 - 1)
#define MATH_FP_ILOGBNAN (-2147483647 - 1)

#define MATH_LN2_L 0.693147180559945309417232121458176568L
#define MATH_LOG2E_L 1.442695040888963407359924681001892137L
#define MATH_PI_L 3.141592653589793238462643383279502884L
#define MATH_PI_2_L 1.570796326794896619231321691639751442L
#define MATH_LOG_PI_L 1.144729885849400174143427351353058711L
#define MATH_LOG_2PI_L 1.837877066409345483560659472811235279L
#define MATH_2_SQRTPI_L 1.128379167095512573896158903121545172L
#define MATH_2PI_L 6.283185307179586476925286766559005768L
#define MATH_SQRT_PI_L 1.772453850905516027298167483341145183L

static double double_from_bits(uint64_t bits) {
    double_shape shape;

    shape.bits = bits;

    return shape.value;
}

static uint64_t double_bits(double value) {
    double_shape shape;

    shape.value = value;

    return shape.bits;
}

static float float_from_bits(uint32_t bits) {
    float_shape shape;

    shape.bits = bits;

    return shape.value;
}

static uint32_t float_bits(float value) {
    float_shape shape;

    shape.value = value;

    return shape.bits;
}

static int double_is_nan(double value) {
    uint64_t bits = double_bits(value);

    return (bits & DOUBLE_EXP_MASK) == DOUBLE_EXP_MASK && (bits & DOUBLE_MANTISSA) != 0;
}

static int double_is_inf(double value) {
    return (double_bits(value) & ~DOUBLE_SIGN_BIT) == DOUBLE_EXP_MASK;
}

static int double_is_finite(double value) {
    return (double_bits(value) & DOUBLE_EXP_MASK) != DOUBLE_EXP_MASK;
}

static int float_is_nan(float value) {
    uint32_t bits = float_bits(value);

    return (bits & FLOAT_EXP_MASK) == FLOAT_EXP_MASK && (bits & FLOAT_MANTISSA) != 0;
}

static int float_is_inf(float value) {
    return (float_bits(value) & ~FLOAT_SIGN_BIT) == FLOAT_EXP_MASK;
}

static double double_quiet_nan(void) {
    return __builtin_nan("");
}

static float float_quiet_nan(void) {
    return __builtin_nanf("");
}

static int ld_is_nan(long double value) {
    return value != value;
}

static int ld_is_inf(long double value) {
    return value == __builtin_infl() || value == -__builtin_infl();
}

static int ld_is_finite(long double value) {
    return !ld_is_nan(value) && !ld_is_inf(value);
}

static void ld_to_bytes(long double value, long_double_bytes* out) {
    __asm__ volatile("fldt %1\n\tfstpt %0" : "=m"(*out) : "m"(value));
}

/* The x87 format keeps the sign in the top bit of the tenth byte. */
static int ld_is_negative(long double value) {
    long_double_bytes bytes;

    ld_to_bytes(value, &bytes);

    return bytes.bytes[9] >> 7;
}

/* ------------------------------------------------------------------ */
/* x87 instruction helpers                                             */
/* ------------------------------------------------------------------ */

static double d_reduce_angle(double value);

/* x87 FSIN/FCOS/FPTAN are only defined for |x| < 2^63: FSIN/FCOS return the
 * argument unchanged and FPTAN sets C2 and pushes nothing.  Reduce larger
 * arguments exactly against the 80-bit 2*pi with FPREM first: the result stays
 * bounded even where the reduction itself loses accuracy. */
static long double ld_reduce_huge(long double value) {
    /* A non-finite value is left to FSIN/FPTAN, which turn it into NaN;
     * FPREM's loop must not be entered with an infinite dividend. */
    if (isfinite(value) && (value >= 0x1p63L || value <= -0x1p63L)) {
        const long double two_pi = 6.28318530717958647692528676655900576839L;
        long double       reduced;

        __asm__ volatile("fldt %2\n\tfldt %1\n\t1:\n\tfprem\n\tfnstsw %%ax\n\t"
                         "testb $4, %%ah\n\tjnz 1b\n\tfstpt %0\n\tfstp %%st(0)"
                         : "=m"(reduced)
                         : "m"(value), "m"(two_pi)
                         : "ax", "cc", "st", "st(1)");

        return reduced;
    }

    return value;
}

static long double ld_abs(long double value) {
    long double result;

    __asm__ volatile("fldt %1\n\tfabs\n\tfstpt %0" : "=m"(result) : "m"(value));

    return result;
}

static long double ld_sqrt(long double value) {
    long double result;

    __asm__ volatile("fldt %1\n\tfsqrt\n\tfstpt %0" : "=m"(result) : "m"(value));

    return result;
}

static long double ld_sin(long double value) {
    long double result;

    value = ld_reduce_huge(value);

    __asm__ volatile("fldt %1\n\tfsin\n\tfstpt %0" : "=m"(result) : "m"(value));

    return result;
}

static long double ld_cos(long double value) {
    long double result;

    value = ld_reduce_huge(value);

    __asm__ volatile("fldt %1\n\tfcos\n\tfstpt %0" : "=m"(result) : "m"(value));

    return result;
}

static long double ld_tan(long double value) {
    long double result;

    value = ld_reduce_huge(value);

    __asm__ volatile("fldt %1\n\tfptan\n\tfstp %%st(0)\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st");

    return result;
}

static long double ld_atan2(long double y, long double x) {
    long double result;

    __asm__ volatile("fldt %1\n\tfldt %2\n\tfpatan\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(y), "m"(x)
                     : "st", "st(1)");

    return result;
}

static long double ld_atan(long double value) {
    long double result;

    __asm__ volatile("fldt %1\n\tfld1\n\tfpatan\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st", "st(1)");

    return result;
}

static long double ld_log(long double value) {
    long double result;

    __asm__ volatile("fldln2\n\tfldt %1\n\tfyl2x\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st", "st(1)");

    return result;
}

static long double ld_log2(long double value) {
    long double result;

    __asm__ volatile("fld1\n\tfldt %1\n\tfyl2x\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st", "st(1)");

    return result;
}

static long double ld_log10(long double value) {
    long double result;

    __asm__ volatile("fldlg2\n\tfldt %1\n\tfyl2x\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st", "st(1)");

    return result;
}

/* 2^value by splitting into an integer and a [-0.5, 0.5] fraction. */
static long double ld_exp2(long double value) {
    long double result;

    __asm__ volatile("fldt %1\n\t"
                     "fld %%st(0)\n\t"
                     "frndint\n\t"
                     "fxch %%st(1)\n\t"
                     "fsub %%st(1), %%st(0)\n\t"
                     "f2xm1\n\t"
                     "fld1\n\t"
                     "faddp\n\t"
                     "fscale\n\t"
                     "fstp %%st(1)\n\t"
                     "fstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "st", "st(1)", "cc");

    return result;
}

#define LD_EXP_OVERFLOW 11000.0L
#define LD_EXP_UNDERFLOW (-11000.0L)

static long double ld_exp(long double value) {
    if (ld_is_nan(value))
        return value;

    if (value > LD_EXP_OVERFLOW)
        return __builtin_infl();

    if (value < LD_EXP_UNDERFLOW)
        return 0.0L;

    return ld_exp2(value * MATH_LOG2E_L);
}

static long double ld_expm1_series(long double value) {
    long double term = value;
    long double sum  = value;
    int         n;

    for (n = 2; n < 60; n++) {
        long double add;

        term *= value / (long double) n;
        add = term;
        sum += add;

        if (ld_abs(add) <= ld_abs(sum) * 1e-20L)
            break;
    }

    return sum;
}

static long double ld_expm1(long double value) {
    if (ld_abs(value) <= 0.5L)
        return ld_expm1_series(value);

    return ld_exp(value) - 1.0L;
}

/* idx 0..3 selects nearest, down, up (towards +/-inf) and truncation. */
static long double ld_round_mode(long double value, unsigned int mode) {
    unsigned short control;
    unsigned short adjusted;
    long double    result;

    __asm__ volatile("fnstcw %0" : "=m"(control));

    adjusted = (unsigned short) ((control & ~0x0c00u) | (mode << 10));

    __asm__ volatile("fldcw %0" : : "m"(adjusted) : "memory");
    __asm__ volatile("fldt %1\n\tfrndint\n\tfstpt %0"
                     : "=m"(result)
                     : "m"(value)
                     : "memory");
    __asm__ volatile("fldcw %0" : : "m"(control) : "memory");

    return result;
}

/* x mod y (nearest == 0) or the IEEE remainder (nearest == 1). */
static long double ld_fprem(long double x, long double y, int nearest) {
    long double result;

    if (nearest) {
        __asm__ volatile("fldt %2\n\t"
                         "fldt %1\n\t"
                         "1:\n\t"
                         "fprem1\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $4, %%ah\n\t"
                         "jnz 1b\n\t"
                         "fstpt %0\n\t"
                         "fstp %%st(0)"
                         : "=m"(result)
                         : "m"(x), "m"(y)
                         : "ax", "cc", "st", "st(1)");
    }
    else {
        __asm__ volatile("fldt %2\n\t"
                         "fldt %1\n\t"
                         "1:\n\t"
                         "fprem\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $4, %%ah\n\t"
                         "jnz 1b\n\t"
                         "fstpt %0\n\t"
                         "fstp %%st(0)"
                         : "=m"(result)
                         : "m"(x), "m"(y)
                         : "ax", "cc", "st", "st(1)");
    }

    return result;
}

/* 2^n built exactly from repeated squaring, never leaving x87 range. */
static long double ld_pow2(int exponent) {
    long double  result = 1.0L;
    long double  base;
    unsigned int magnitude;

    if (exponent < 0) {
        magnitude = (unsigned int) (-(exponent + 1)) + 1u;
        base      = 0.5L;
    }
    else {
        magnitude = (unsigned int) exponent;
        base      = 2.0L;
    }

    while (magnitude != 0) {
        if (magnitude & 1u)
            result *= base;

        magnitude >>= 1;
        if (magnitude != 0)
            base *= base;
    }

    return result;
}

static long double ld_scalbn_exact(long double value, int exponent) {
    if (value == 0.0L || !ld_is_finite(value) || exponent == 0)
        return value;

    if (exponent > 40000)
        return ld_is_negative(value) ? -__builtin_infl() : __builtin_infl();

    if (exponent < -40000)
        return ld_is_negative(value) ? -0.0L : 0.0L;

    while (exponent > 1000) {
        value *= 0x1p1000L;
        exponent -= 1000;
    }

    while (exponent < -1000) {
        value *= 0x1p-1000L;
        exponent += 1000;
    }

    return value * ld_pow2(exponent);
}

/* ------------------------------------------------------------------ */
/* Rounding and decomposition                                          */
/* ------------------------------------------------------------------ */

static double d_trunc(double value) {
    uint64_t bits = double_bits(value);

    int exponent = (int) ((bits >> 52) & 0x7ff);

    if (exponent >= 0x7ff)
        return value;

    if (exponent >= 1075) {
        /* |value| >= 2^52: the mantissa holds no fractional bits. */
        return value;
    }

    if (exponent < 1023) {
        /* |value| < 1: truncation is a signed zero. */
        return double_from_bits(bits & DOUBLE_SIGN_BIT);
    }

    bits &= ~((1ULL << (1075 - exponent)) - 1);

    return double_from_bits(bits);
}

static double d_floor(double value) {
    double truncated = d_trunc(value);

    if (truncated != value && value < 0.0)
        truncated -= 1.0;

    return truncated;
}

static double d_ceil(double value) {
    double truncated = d_trunc(value);

    if (truncated != value && value > 0.0)
        truncated += 1.0;

    return truncated;
}

static double d_round(double value) {
    double truncated = d_trunc(value);
    double fraction  = value - truncated;

    if (fraction >= 0.5)
        truncated += 1.0;
    else if (fraction <= -0.5)
        truncated -= 1.0;

    return truncated;
}

static double d_modf(double value, double* integral) {
    double truncated;

    if (double_is_inf(value)) {
        *integral = value;

        return double_from_bits(double_bits(value) & DOUBLE_SIGN_BIT);
    }

    if (double_is_nan(value) || value == 0.0) {
        *integral = value;

        return value;
    }

    truncated = d_trunc(value);
    *integral = truncated;

    if (truncated == value)
        return double_from_bits(double_bits(value) & DOUBLE_SIGN_BIT);

    return value - truncated;
}

static float f_modf(float value, float* integral) {
    float truncated;

    if (float_is_inf(value)) {
        *integral = value;

        return float_from_bits(float_bits(value) & FLOAT_SIGN_BIT);
    }

    if (float_is_nan(value) || value == 0.0f) {
        *integral = value;

        return value;
    }

    truncated = (float) d_trunc((double) value);
    *integral = truncated;

    if (truncated == value)
        return float_from_bits(float_bits(value) & FLOAT_SIGN_BIT);

    return value - truncated;
}

static long double ld_modf(long double value, long double* integral) {
    long double truncated;

    if (ld_is_inf(value)) {
        *integral = value;

        return ld_is_negative(value) ? -0.0L : 0.0L;
    }

    if (ld_is_nan(value) || value == 0.0L) {
        *integral = value;

        return value;
    }

    truncated = ld_round_mode(value, 3);
    *integral = truncated;

    if (truncated == value)
        return ld_is_negative(value) ? -0.0L : 0.0L;

    return value - truncated;
}

static double d_frexp(double value, int* exponent) {
    uint64_t bits = double_bits(value);

    int biased = (int) ((bits >> 52) & 0x7ff);

    if (biased == 0) {
        if ((bits & DOUBLE_MANTISSA) == 0) {
            *exponent = 0;

            return value;
        }

        /* Subnormal: scale into the normal range, then undo the scale. */
        value *= 0x1p54;
        bits   = double_bits(value);
        biased = (int) ((bits >> 52) & 0x7ff) - 54;
    }
    else if (biased == 0x7ff) {
        *exponent = 0;

        return value;
    }

    *exponent = biased - 1022;
    bits = (bits & DOUBLE_SIGN_BIT) | ((uint64_t) 1022 << 52) | (bits & DOUBLE_MANTISSA);

    return double_from_bits(bits);
}

static long double ld_frexp(long double value, int* exponent) {
    long double significand;
    int         binary_exponent = 0;

    if (!ld_is_finite(value) || value == 0.0L) {
        *exponent = 0;

        return value;
    }

    /* fxtract yields value = significand * 2^exponent, significand in [1,2). */
    __asm__ volatile("fldt %2\n\tfxtract\n\tfxch %%st(1)\n\tfistpl %0\n\tfstpt %1"
                     : "=m"(binary_exponent), "=m"(significand)
                     : "m"(value)
                     : "st", "st(1)", "cc");

    *exponent = binary_exponent + 1;

    return significand * 0.5L;
}

static double d_ldexp(double value, int exponent) {
    return (double) ld_scalbn_exact((long double) value, exponent);
}

static double d_scalbn(double value, int exponent) {
    return (double) ld_scalbn_exact((long double) value, exponent);
}

static float f_scalbn(float value, int exponent) {
    return (float) ld_scalbn_exact((long double) value, exponent);
}

static int d_ilogb(double value) {
    uint64_t bits = double_bits(value);

    int exponent = (int) ((bits >> 52) & 0x7ff);

    if (exponent == 0) {
        if ((bits & DOUBLE_MANTISSA) == 0)
            return MATH_FP_ILOGB0;

        value *= 0x1p54;
        exponent = (int) ((double_bits(value) >> 52) & 0x7ff) - 54 - 1023;

        return exponent;
    }

    if (exponent == 0x7ff)
        return (bits & DOUBLE_MANTISSA) ? MATH_FP_ILOGBNAN : 2147483647;

    return exponent - 1023;
}

static int f_ilogb(float value) {
    uint32_t bits = float_bits(value);

    int exponent = (int) ((bits >> 23) & 0xff);

    if (exponent == 0) {
        if ((bits & FLOAT_MANTISSA) == 0)
            return MATH_FP_ILOGB0;

        value *= 0x1p25f;
        exponent = (int) ((float_bits(value) >> 23) & 0xff) - 25 - 127;

        return exponent;
    }

    if (exponent == 0xff)
        return (bits & FLOAT_MANTISSA) ? MATH_FP_ILOGBNAN : 2147483647;

    return exponent - 127;
}

static double d_logb(double value) {
    if (value == 0.0)
        return -__builtin_inf();

    if (double_is_inf(value) || double_is_nan(value))
        return value;

    return (double) d_ilogb(value);
}

static float f_logb(float value) {
    if (value == 0.0f)
        return -__builtin_inff();

    if (float_is_inf(value) || float_is_nan(value))
        return value;

    return (float) f_ilogb(value);
}

/* ------------------------------------------------------------------ */
/* Elementary arithmetic                                               */
/* ------------------------------------------------------------------ */

static double d_fabs(double value) {
    return double_from_bits(double_bits(value) & ~DOUBLE_SIGN_BIT);
}

static double d_copysign(double magnitude, double sign) {
    return double_from_bits((double_bits(magnitude) & ~DOUBLE_SIGN_BIT) |
                            (double_bits(sign) & DOUBLE_SIGN_BIT));
}

static float f_copysign(float magnitude, float sign) {
    return float_from_bits((float_bits(magnitude) & ~FLOAT_SIGN_BIT) |
                           (float_bits(sign) & FLOAT_SIGN_BIT));
}

static long double ld_copysign(long double magnitude, long double sign) {
    long double result = ld_abs(magnitude);

    return ld_is_negative(sign) ? -result : result;
}

static double x87_sqrt(double value) {
    /* SSE2 sqrtsd does not exist under -mno-sse; x87 fsqrt computes the
     * exact square root in 80-bit precision, but the conversion to double
     * rounds a second time.  Keep the neighbour with the smaller exact
     * residual. */
    double result = (double) ld_sqrt((long double) value);

    const double residual = fma(-result, result, value);

    if (residual > 0.0) {
        const double next = nextafter(result, __builtin_inf());

        if (-fma(-next, next, value) < residual)
            result = next;
    }
    else if (residual < 0.0) {
        const double previous = nextafter(result, 0.0);

        if (fma(-previous, previous, value) < -residual)
            result = previous;
    }

    return result;
}

static double x87_frem(double x, double y, int nearest) {
    double result;

    if (nearest) {
        __asm__ volatile("fldl %2\n\t"
                         "fldl %1\n\t"
                         "1:\n\t"
                         "fprem1\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $4, %%ah\n\t"
                         "jnz 1b\n\t"
                         "fstpl %0\n\t"
                         "fstp %%st(0)"
                         : "=m"(result)
                         : "m"(x), "m"(y)
                         : "ax", "cc", "st", "st(1)");
    }
    else {
        __asm__ volatile("fldl %2\n\t"
                         "fldl %1\n\t"
                         "1:\n\t"
                         "fprem\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $4, %%ah\n\t"
                         "jnz 1b\n\t"
                         "fstpl %0\n\t"
                         "fstp %%st(0)"
                         : "=m"(result)
                         : "m"(x), "m"(y)
                         : "ax", "cc", "st", "st(1)");
    }

    return result;
}

static double d_fmod(double x, double y) {
    if (double_is_nan(x) || double_is_nan(y) || double_is_inf(x) || y == 0.0)
        return double_quiet_nan();

    if (double_is_inf(y))
        return x;

    if (x == 0.0)
        return x;

    return x87_frem(x, y, 0);
}

static double d_remainder(double x, double y) {
    if (double_is_nan(x) || double_is_nan(y) || double_is_inf(x) || y == 0.0)
        return double_quiet_nan();

    if (double_is_inf(y))
        return x;

    if (x == 0.0)
        return x;

    return x87_frem(x, y, 1);
}

static long double ld_fmod(long double x, long double y) {
    if (ld_is_nan(x) || ld_is_nan(y) || ld_is_inf(x) || y == 0.0L)
        return __builtin_nanl("");

    if (ld_is_inf(y))
        return x;

    if (x == 0.0L)
        return x;

    return ld_fprem(x, y, 0);
}

static double d_fmin(double x, double y) {
    uint64_t x_bits = double_bits(x);
    uint64_t y_bits = double_bits(y);

    if (double_is_nan(x))
        return y;

    if (double_is_nan(y))
        return x;

    if (x == 0.0 && y == 0.0)
        return double_from_bits(x_bits | y_bits);

    return x < y ? x : y;
}

static double d_fmax(double x, double y) {
    uint64_t x_bits = double_bits(x);
    uint64_t y_bits = double_bits(y);

    if (double_is_nan(x))
        return y;

    if (double_is_nan(y))
        return x;

    if (x == 0.0 && y == 0.0)
        return double_from_bits(x_bits & y_bits);

    return x > y ? x : y;
}

static float f_fmin(float x, float y) {
    uint32_t x_bits = float_bits(x);
    uint32_t y_bits = float_bits(y);

    if (float_is_nan(x))
        return y;

    if (float_is_nan(y))
        return x;

    if (x == 0.0f && y == 0.0f)
        return float_from_bits(x_bits | y_bits);

    return x < y ? x : y;
}

static float f_fmax(float x, float y) {
    uint32_t x_bits = float_bits(x);
    uint32_t y_bits = float_bits(y);

    if (float_is_nan(x))
        return y;

    if (float_is_nan(y))
        return x;

    if (x == 0.0f && y == 0.0f)
        return float_from_bits(x_bits & y_bits);

    return x > y ? x : y;
}

static long double ld_fmin(long double x, long double y) {
    if (ld_is_nan(x))
        return y;

    if (ld_is_nan(y))
        return x;

    if (x == 0.0L && y == 0.0L)
        return ld_is_negative(x) ? x : y;

    return x < y ? x : y;
}

static long double ld_fmax(long double x, long double y) {
    if (ld_is_nan(x))
        return y;

    if (ld_is_nan(y))
        return x;

    if (x == 0.0L && y == 0.0L)
        return ld_is_negative(x) ? y : x;

    return x > y ? x : y;
}

static double d_fdim(double x, double y) {
    if (double_is_nan(x))
        return x;

    if (double_is_nan(y))
        return y;

    return x > y ? x - y : 0.0;
}

static float f_fdim(float x, float y) {
    if (float_is_nan(x))
        return x;

    if (float_is_nan(y))
        return y;

    return x > y ? x - y : 0.0f;
}

static double d_nextafter(double x, double y) {
    uint64_t x_bits = double_bits(x);
    uint64_t y_bits = double_bits(y);

    if (double_is_nan(x) || double_is_nan(y))
        return x + y;

    if (x_bits == y_bits)
        return y;

    if (x == 0.0)
        return double_from_bits((y_bits & DOUBLE_SIGN_BIT) | 1ULL);

    if (y > x) {
        /* Step towards +inf: increment for positive, decrement for negative. */
        x_bits += (x_bits & DOUBLE_SIGN_BIT) ? (uint64_t) -1 : 1;
    }
    else {
        x_bits += (x_bits & DOUBLE_SIGN_BIT) ? 1 : (uint64_t) -1;
    }

    return double_from_bits(x_bits);
}

static float f_nextafter(float x, float y) {
    uint32_t x_bits = float_bits(x);
    uint32_t y_bits = float_bits(y);

    if (float_is_nan(x) || float_is_nan(y))
        return x + y;

    if (x_bits == y_bits)
        return y;

    if (x == 0.0f)
        return float_from_bits((y_bits & FLOAT_SIGN_BIT) | 1U);

    if (y > x)
        x_bits += (x_bits & FLOAT_SIGN_BIT) ? (uint32_t) -1 : 1;
    else
        x_bits += (x_bits & FLOAT_SIGN_BIT) ? 1 : (uint32_t) -1;

    return float_from_bits(x_bits);
}

static double d_fma(double x, double y, double z) {
    /*
     * x87 long double carries a 64-bit significand, so the product (106
     * bits) and the sum are computed with a single rounding to 64 bits
     * before the final conversion to double.  That is not bit-exactly a
     * fused multiply-add (double rounding is possible in principle), but
     * it is far closer than x*y+z in double and needs no libcall.
     */
    return (double) ((long double) x * (long double) y + (long double) z);
}

static float f_fma(float x, float y, float z) {
    return (float) ((long double) x * (long double) y + (long double) z);
}

/* ------------------------------------------------------------------ */
/* Powers and roots                                                    */
/* ------------------------------------------------------------------ */

static double d_hypot(double x, double y) {
    double      ax;
    double      ay;
    long double ratio;

    if (double_is_inf(x) || double_is_inf(y))
        return __builtin_inf();

    if (double_is_nan(x) || double_is_nan(y))
        return double_quiet_nan();

    ax = d_fabs(x);
    ay = d_fabs(y);
    if (ay > ax) {
        double swap = ax;

        ax = ay;
        ay = swap;
    }

    if (ax == 0.0)
        return 0.0;

    /* Scale by the larger operand so nothing overflows before the sqrt. */
    ratio = (long double) ay / (long double) ax;

    return (double) ((long double) ax * ld_sqrt(1.0L + ratio * ratio));
}

static double d_cbrt(double value) {
    long double t;
    long double root;
    int         negative;
    int         scale = 0;

    if (value == 0.0 || double_is_inf(value) || double_is_nan(value))
        return value;

    negative = (double_bits(value) & DOUBLE_SIGN_BIT) != 0;
    t        = d_fabs(value);

    /* Lift subnormals into the normal range; cbrt(2^900) == 2^300. */
    if (t < 0x1p-900) {
        t *= 0x1p900;
        scale = 300;
    }

    root = ld_exp2(ld_log2(t) / 3.0L);
    root = root - (root * root * root - t) / (3.0L * root * root);

    if (scale != 0)
        root = root / ld_pow2(scale);

    return negative ? -(double) root : (double) root;
}

/* ------------------------------------------------------------------ */
/* Trigonometry                                                        */
/* ------------------------------------------------------------------ */

/*
 * x87 fsin/fcos do their own reduction but only for |x| < 2^63; beyond
 * that they return the argument unchanged.  A long-double fprem against
 * 2*pi keeps the result bounded (at reduced accuracy, since 2*pi cannot be
 * represented exactly for arguments that large).
 */
static double d_reduce_angle(double value) {
    if (d_fabs(value) < 0x1p63)
        return value;

    return (double) ld_fprem((long double) value, MATH_2PI_L, 0);
}

/* The angle is reduced in double first; x87 fsin then sees |value| <= pi,
 * where its own limited argument reduction is harmless.  Accuracy for huge
 * arguments is therefore d_reduce_angle's. */
static double d_sin(double value) {
    if (!double_is_finite(value))
        return double_quiet_nan();

    return (double) ld_sin((long double) d_reduce_angle(value));
}

static double d_cos(double value) {
    if (!double_is_finite(value))
        return double_quiet_nan();

    return (double) ld_cos((long double) d_reduce_angle(value));
}

static double d_tan(double value) {
    if (value == 0.0)
        return value;

    if (!double_is_finite(value))
        return double_quiet_nan();

    return (double) ld_tan((long double) d_reduce_angle(value));
}

static double d_atan(double value) {
    return (double) ld_atan((long double) value);
}

static double d_atan2(double y, double x) {
    return (double) ld_atan2((long double) y, (long double) x);
}

static double d_asin(double value) {
    long double x;
    long double complement;

    if (double_is_nan(value))
        return value;

    x = value;

    if (x > 1.0L || x < -1.0L)
        return double_quiet_nan();

    if (x == 1.0L)
        return (double) MATH_PI_2_L;

    if (x == -1.0L)
        return (double) -MATH_PI_2_L;

    /* (1-x)*(1+x) keeps full precision as x approaches +/-1. */
    complement = ld_sqrt((1.0L - x) * (1.0L + x));

    return (double) ld_atan2(x, complement);
}

static double d_acos(double value) {
    long double x;
    long double complement;

    if (double_is_nan(value))
        return value;

    x = value;

    if (x > 1.0L || x < -1.0L)
        return double_quiet_nan();

    if (x == 1.0L)
        return 0.0;

    if (x == -1.0L)
        return (double) MATH_PI_L;

    complement = ld_sqrt((1.0L - x) * (1.0L + x));

    return (double) ld_atan2(complement, x);
}

/* ------------------------------------------------------------------ */
/* Exponentials and logarithms                                         */
/* ------------------------------------------------------------------ */

static double d_exp(double value) {
    if (double_is_nan(value))
        return value;

    return (double) ld_exp((long double) value);
}

static double d_exp2(double value) {
    if (double_is_nan(value))
        return value;

    if (value > 20000.0)
        return __builtin_inf();

    if (value < -20000.0)
        return 0.0;

    return (double) ld_exp2((long double) value);
}

static double d_log(double value) {
    return (double) ld_log((long double) value);
}

static double d_log2(double value) {
    return (double) ld_log2((long double) value);
}

static double d_log10(double value) {
    return (double) ld_log10((long double) value);
}

static double d_log1p(double value) {
    long double x;
    long double power;
    long double sum;
    int         n;

    if (double_is_nan(value))
        return value;

    if (d_fabs(value) <= 0.25) {
        /* log(1+x) = x - x^2/2 + x^3/3 - ...; no cancellation near zero. */
        x     = value;
        power = x;
        sum   = x;

        for (n = 2; n < 60; n++) {
            long double add;

            power *= -x;
            add = power / (long double) n;
            sum += add;

            if (ld_abs(add) <= ld_abs(sum) * 1e-20L)
                break;
        }

        return (double) sum;
    }

    return (double) ld_log(1.0L + (long double) value);
}

static double d_expm1(double value) {
    if (double_is_nan(value) || value == 0.0)
        return value;

    return (double) ld_expm1((long double) value);
}

static int d_is_odd_integer(double value) {
    if (!double_is_finite(value) || d_trunc(value) != value)
        return 0;

    if (d_fabs(value) >= 0x1p53) {
        /* Every double at this magnitude is an even integer. */
        return 0;
    }

    return d_fmod(value, 2.0) != 0.0;
}

static int d_is_integer(double value) {
    return double_is_finite(value) && d_trunc(value) == value;
}

static double d_pow(double base, double exponent) {
    int         negative_result = 0;
    long double magnitude;
    long double scaled;

    if (exponent == 0.0)
        return 1.0;

    if (base == 1.0)
        return 1.0;

    if (double_is_nan(base) || double_is_nan(exponent))
        return double_quiet_nan();

    if (exponent == 1.0)
        return base;

    if (base == 0.0) {
        int odd = (double_bits(base) & DOUBLE_SIGN_BIT) && d_is_odd_integer(exponent);

        if (exponent > 0.0)
            return odd ? -0.0 : 0.0;

        return odd ? -__builtin_inf() : __builtin_inf();
    }

    if (double_is_inf(exponent)) {
        double magnitude_base = d_fabs(base);
        if (magnitude_base == 1.0)
            return 1.0;

        if ((magnitude_base > 1.0) == (exponent > 0.0))
            return __builtin_inf();

        return 0.0;
    }

    if (double_is_inf(base)) {
        int odd = (base < 0.0) && d_is_odd_integer(exponent);

        if (exponent > 0.0)
            return odd ? -__builtin_inf() : __builtin_inf();

        return odd ? -0.0 : 0.0;
    }

    if (base < 0.0) {
        if (!d_is_integer(exponent))
            return double_quiet_nan();

        negative_result = d_is_odd_integer(exponent);
    }

    magnitude = (long double) d_fabs(base);
    scaled    = (long double) exponent * ld_log2(magnitude);
    if (scaled > 20000.0L)
        return negative_result ? -__builtin_inf() : __builtin_inf();

    if (scaled < -20000.0L)
        return negative_result ? -0.0 : 0.0;

    magnitude = ld_exp2(scaled);

    return negative_result ? -(double) magnitude : (double) magnitude;
}

/* ------------------------------------------------------------------ */
/* Hyperbolic functions                                                */
/* ------------------------------------------------------------------ */

static long double ld_sinh_series(long double value) {
    long double square = value * value;
    long double term   = value;
    long double sum    = value;
    int         n;

    for (n = 1; n < 40; n++) {
        term *= square / ((long double) (2 * n) * (long double) (2 * n + 1));
        sum += term;

        if (ld_abs(term) <= ld_abs(sum) * 1e-20L)
            break;
    }

    return sum;
}

static long double ld_cosh_series(long double value) {
    long double square = value * value;
    long double term   = 1.0L;
    long double sum    = 1.0L;
    int         n;

    for (n = 1; n < 40; n++) {
        term *= square / ((long double) (2 * n - 1) * (long double) (2 * n));
        sum += term;

        if (ld_abs(term) <= ld_abs(sum) * 1e-20L)
            break;
    }

    return sum;
}

static double d_sinh(double value) {
    long double x;

    if (value == 0.0 || double_is_inf(value) || double_is_nan(value))
        return value;

    x = value;

    if (ld_abs(x) <= 0.5L)
        return (double) ld_sinh_series(x);

    return (double) ((ld_exp(x) - 1.0L / ld_exp(x)) * 0.5L);
}

static double d_cosh(double value) {
    long double x;

    if (double_is_nan(value))
        return value;

    if (double_is_inf(value))
        return __builtin_inf();

    x = value;

    if (ld_abs(x) <= 0.5L)
        return (double) ld_cosh_series(x);

    return (double) ((ld_exp(x) + 1.0L / ld_exp(x)) * 0.5L);
}

static double d_acosh(double value) {
    long double x;

    if (double_is_nan(value))
        return value;

    if (value < 1.0)
        return double_quiet_nan();

    if (value == 1.0)
        return 0.0;

    x = value;

    return (double) ld_log(x + ld_sqrt(x - 1.0L) * ld_sqrt(x + 1.0L));
}

static double d_asinh(double value) {
    long double x;
    long double result;

    if (double_is_nan(value) || value == 0.0 || double_is_inf(value))
        return value;

    x = ld_abs((long double) value);
    if (x > 1.0e150L)
        result = ld_log(x) + MATH_LN2_L;
    else
        result = ld_log(x + ld_sqrt(x * x + 1.0L));

    return (double) (value < 0.0 ? -result : result);
}

static double d_atanh(double value) {
    long double x;
    long double result;

    if (double_is_nan(value))
        return value;

    if (value == 1.0)
        return __builtin_inf();

    if (value == -1.0)
        return -__builtin_inf();

    x = value;

    if (x > 1.0L || x < -1.0L)
        return double_quiet_nan();

    if (x == 0.0L)
        return value;

    result = 0.5L * ld_log((1.0L + x) / (1.0L - x));

    return (double) result;
}

static double d_tanh(double value) {
    long double x;
    long double numerator;

    if (double_is_nan(value) || value == 0.0)
        return value;

    if (double_is_inf(value))
        return value > 0.0 ? 1.0 : -1.0;

    x = value;

    if (ld_abs(x) >= 20.0L)
        return x > 0.0L ? 1.0 : -1.0;

    /* tanh(x) = expm1(2x) / (expm1(2x) + 2); stable down to tiny x. */
    numerator = ld_expm1(2.0L * x);

    return (double) (numerator / (numerator + 2.0L));
}

/* ------------------------------------------------------------------ */
/* Error and gamma functions                                           */
/* ------------------------------------------------------------------ */

static long double ld_erf_series(long double x) {
    long double square = x * x;
    long double term   = x;
    long double sum    = x;
    int         n;

    for (n = 1; n < 100; n++) {
        long double add;

        term *= -square / (long double) n;
        add = term / (long double) (2 * n + 1);
        sum += add;

        if (ld_abs(add) <= ld_abs(sum) * 1e-20L)
            break;
    }

    return sum * MATH_2_SQRTPI_L;
}

/*
 * Continued fraction (Abramowitz & Stegun 7.1.14), evaluated with the
 * modified Lentz method:
 *   erfc(x) = exp(-x^2)/sqrt(pi) / (x + 1/(2x + 2/(x + 3/(2x + ...))))
 */
static long double ld_erfc_continued_fraction(long double x) {
    const long double tiny        = 1e-4000L;
    long double       fraction    = tiny;
    long double       last        = tiny;
    long double       denominator = 0.0L;
    int               i;

    for (i = 1; i < 300; i++) {
        long double numerator   = (i == 1) ? 1.0L : (long double) (i - 1);
        long double coefficient = (i & 1) ? x : 2.0L * x;
        long double delta;

        denominator = coefficient + numerator * denominator;
        if (denominator == 0.0L)
            denominator = tiny;

        last = coefficient + numerator / last;
        if (last == 0.0L)
            last = tiny;

        denominator = 1.0L / denominator;
        delta       = last * denominator;
        fraction *= delta;

        if (ld_abs(delta - 1.0L) <= 1e-19L)
            break;
    }

    return ld_exp(-x * x) * fraction / MATH_SQRT_PI_L;
}

static long double ld_erf(long double x) {
    if (ld_is_nan(x))
        return x;

    if (ld_is_inf(x))
        return x > 0.0L ? 1.0L : -1.0L;

    if (x > 2.5L)
        return 1.0L - ld_erfc_continued_fraction(x);

    if (x < -2.5L)
        return ld_erfc_continued_fraction(-x) - 1.0L;

    return ld_erf_series(x);
}

static long double ld_erfc(long double x) {
    if (ld_is_nan(x))
        return x;

    if (ld_is_inf(x))
        return x > 0.0L ? 0.0L : 2.0L;

    if (x >= 2.5L)
        return ld_erfc_continued_fraction(x);

    if (x <= -2.5L)
        return 2.0L - ld_erfc_continued_fraction(-x);

    return 1.0L - ld_erf_series(x);
}

static long double ld_lgamma_positive(long double x) {
    long double result = 0.0L;
    long double inverse;
    long double inverse2;

    while (x < 10.0L) {
        result -= ld_log(x);
        x += 1.0L;
    }

    inverse  = 1.0L / x;
    inverse2 = inverse * inverse;
    result += (x - 0.5L) * ld_log(x) - x + 0.5L * MATH_LOG_2PI_L;
    result +=
        inverse *
        (1.0L / 12.0L +
         inverse2 *
             (-1.0L / 360.0L +
              inverse2 * (1.0L / 1260.0L +
                          inverse2 * (-1.0L / 1680.0L +
                                      inverse2 * (1.0L / 1188.0L +
                                                  inverse2 * (-691.0L / 360360.0L))))));

    return result;
}

static long double ld_lgamma(long double x) {
    if (ld_is_nan(x))
        return x;

    if (ld_is_inf(x))
        return __builtin_infl();

    if (x == 1.0L || x == 2.0L)
        return 0.0L;

    if (x <= 0.0L) {
        if (x == 0.0L || x == ld_round_mode(x, 3))
            return __builtin_infl();

        return MATH_LOG_PI_L - ld_log(ld_abs(ld_sin(MATH_PI_L * x))) -
               ld_lgamma_positive(1.0L - x);
    }

    return ld_lgamma_positive(x);
}

static long double ld_tgamma(long double x) {
    long double magnitude;
    long double sine;

    if (ld_is_nan(x))
        return x;

    if (ld_is_inf(x))
        return x > 0.0L ? __builtin_infl() : __builtin_nanl("");

    if (x == 0.0L)
        return ld_is_negative(x) ? -__builtin_infl() : __builtin_infl();

    if (x > 0.0L) {
        magnitude = ld_lgamma_positive(x);
        if (magnitude > LD_EXP_OVERFLOW)
            return __builtin_infl();

        return ld_exp(magnitude);
    }

    if (x == 0.0L || x == ld_round_mode(x, 3))
        return __builtin_nanl("");

    /* Reflection: Gamma(x) = pi / (sin(pi*x) * Gamma(1-x)); sign follows sine. */
    sine      = ld_sin(MATH_PI_L * x);
    magnitude = MATH_LOG_PI_L - ld_log(ld_abs(sine)) - ld_lgamma_positive(1.0L - x);
    magnitude = ld_exp(magnitude);

    return sine < 0.0L ? -magnitude : magnitude;
}

static double d_erf(double value) {
    return (double) ld_erf((long double) value);
}

static double d_erfc(double value) {
    return (double) ld_erfc((long double) value);
}

static double d_lgamma(double value) {
    return (double) ld_lgamma((long double) value);
}

static double d_tgamma(double value) {
    return (double) ld_tgamma((long double) value);
}

/* ------------------------------------------------------------------ */
/* Exported double functions                                           */
/* ------------------------------------------------------------------ */

double fabs(double value) {
    return d_fabs(value);
}

double floor(double value) {
    return d_floor(value);
}

double ceil(double value) {
    return d_ceil(value);
}

double trunc(double value) {
    return d_trunc(value);
}

double round(double value) {
    return d_round(value);
}

long int lround(double value) {
    return (long int) d_round(value);
}

long long int llround(double value) {
    return (long long int) d_round(value);
}

double sqrt(double value) {
    return x87_sqrt(value);
}

double rint(double value) {
    double truncated = d_trunc(value);
    double fraction  = value - truncated;

    if (fraction > 0.5)
        return truncated + 1.0;

    if (fraction < -0.5)
        return truncated - 1.0;

    if (fraction == 0.5 || fraction == -0.5) {
        /* Ties round to the even neighbour. */
        double half = truncated / 2.0;

        if (d_trunc(half) != half)
            return truncated + (fraction > 0.0 ? 1.0 : -1.0);
    }

    return truncated;
}

double nearbyint(double value) {
    return rint(value);
}

long int lrint(double value) {
    return (long int) rint(value);
}

long long int llrint(double value) {
    return (long long int) rint(value);
}

double scalbln(double value, long int exponent) {
    return d_ldexp(value, (int) exponent);
}

double fmod(double numerator, double denominator) {
    return d_fmod(numerator, denominator);
}

double remainder(double numerator, double denominator) {
    return d_remainder(numerator, denominator);
}

double ldexp(double value, int exponent) {
    return d_ldexp(value, exponent);
}

double scalbn(double value, int exponent) {
    return d_scalbn(value, exponent);
}

double frexp(double value, int* exponent) {
    return d_frexp(value, exponent);
}

double modf(double value, double* integral) {
    return d_modf(value, integral);
}

int ilogb(double value) {
    return d_ilogb(value);
}

double logb(double value) {
    return d_logb(value);
}

double copysign(double magnitude, double sign) {
    return d_copysign(magnitude, sign);
}

double nextafter(double from, double to) {
    return d_nextafter(from, to);
}

double fmin(double left, double right) {
    return d_fmin(left, right);
}

double fmax(double left, double right) {
    return d_fmax(left, right);
}

double fdim(double left, double right) {
    return d_fdim(left, right);
}

double fma(double x, double y, double z) {
    return d_fma(x, y, z);
}

double remquo(double numerator, double denominator, int* quotient) {
    const double result = remainder(numerator, denominator);

    if (quotient != 0) {
        /* A domain error leaves the value unspecified; use glibc's zero. */
        if (!isfinite(numerator) || isnan(denominator) || denominator == 0.0 ||
            isinf(denominator)) {
            *quotient = 0;
        }
        else {
            double scaled_x = numerator;
            double scaled_y = denominator;
            double scaled_r = result;

            /* Scale dividend, divisor and remainder by the same power of
             * two so 8*y cannot overflow; the quotient is unchanged. */
            int y_exponent = 0;

            (void) frexp(fabs(scaled_y), &y_exponent);

            if (y_exponent > 0) {
                scaled_x = ldexp(scaled_x, -y_exponent);
                scaled_y = ldexp(scaled_y, -y_exponent);
                scaled_r = ldexp(scaled_r, -y_exponent);
            }

            /* x = q*y + r exactly, so q mod 8 = ((x mod 8|y|) - r)/y and
             * fmod is exact; the reduced value is an integer in (-8, 8). */
            const double reduced =
                (fmod(scaled_x, 8.0 * fabs(scaled_y)) - scaled_r) / scaled_y;

            *quotient = (int) nearbyint(reduced);
        }
    }

    return result;
}

double hypot(double left, double right) {
    return d_hypot(left, right);
}

double acosh(double value) {
    return d_acosh(value);
}

double asinh(double value) {
    return d_asinh(value);
}

double atanh(double value) {
    return d_atanh(value);
}

double cbrt(double value) {
    return d_cbrt(value);
}

double pow(double base, double exponent) {
    return d_pow(base, exponent);
}

double exp(double value) {
    return d_exp(value);
}

double exp2(double value) {
    return d_exp2(value);
}

double expm1(double value) {
    return d_expm1(value);
}

double log(double value) {
    return d_log(value);
}

double log2(double value) {
    return d_log2(value);
}

double log10(double value) {
    return d_log10(value);
}

double log1p(double value) {
    return d_log1p(value);
}

double sin(double value) {
    return d_sin(value);
}

double cos(double value) {
    return d_cos(value);
}

double tan(double value) {
    return d_tan(value);
}

double asin(double value) {
    return d_asin(value);
}

double acos(double value) {
    return d_acos(value);
}

double atan(double value) {
    return d_atan(value);
}

double atan2(double y, double x) {
    return d_atan2(y, x);
}

double sinh(double value) {
    return d_sinh(value);
}

double cosh(double value) {
    return d_cosh(value);
}

double tanh(double value) {
    return d_tanh(value);
}

double erf(double value) {
    return d_erf(value);
}

double erfc(double value) {
    return d_erfc(value);
}

double lgamma(double value) {
    return d_lgamma(value);
}

double tgamma(double value) {
    return d_tgamma(value);
}

double nan(const char* tag) {
    (void) tag;

    return double_quiet_nan();
}

/* ------------------------------------------------------------------ */
/* Exported float functions (computed in double)                       */
/* ------------------------------------------------------------------ */

#define FLOAT_WRAP1(name, core)              \
    float name(float value) {                \
        return (float) core((double) value); \
    }

#define FLOAT_WRAP2(name, core)                             \
    float name(float left, float right) {                   \
        return (float) core((double) left, (double) right); \
    }

FLOAT_WRAP1(acosf, d_acos)
FLOAT_WRAP1(asinf, d_asin)
FLOAT_WRAP1(atanf, d_atan)
FLOAT_WRAP1(coshf, d_cosh)
FLOAT_WRAP1(sinhf, d_sinh)
FLOAT_WRAP1(tanhf, d_tanh)
FLOAT_WRAP1(acoshf, d_acosh)
FLOAT_WRAP1(asinhf, d_asinh)
FLOAT_WRAP1(atanhf, d_atanh)
FLOAT_WRAP1(log10f, d_log10)
FLOAT_WRAP1(log1pf, d_log1p)
FLOAT_WRAP1(log2f, d_log2)
FLOAT_WRAP1(exp2f, d_exp2)
FLOAT_WRAP1(roundf, d_round)

long int lroundf(float value) {
    return (long int) d_round((double) value);
}

long long int llroundf(float value) {
    return (long long int) d_round((double) value);
}

FLOAT_WRAP1(truncf, d_trunc)
FLOAT_WRAP1(cbrtf, d_cbrt)
FLOAT_WRAP1(expm1f, d_expm1)
FLOAT_WRAP1(erff, d_erf)
FLOAT_WRAP1(erfcf, d_erfc)
FLOAT_WRAP1(lgammaf, d_lgamma)
FLOAT_WRAP1(tgammaf, d_tgamma)

FLOAT_WRAP1(fabsf, d_fabs)
FLOAT_WRAP1(floorf, d_floor)
FLOAT_WRAP1(ceilf, d_ceil)
FLOAT_WRAP1(sinf, d_sin)
FLOAT_WRAP1(cosf, d_cos)
FLOAT_WRAP1(tanf, d_tan)
FLOAT_WRAP1(expf, d_exp)
FLOAT_WRAP1(logf, d_log)

float sqrtf(float value) {
    return (float) sqrt((double) value);
}

float frexpf(float value, int* exponent) {
    return (float) d_frexp((double) value, exponent);
}

float ldexpf(float value, int exponent) {
    return (float) d_ldexp((double) value, exponent);
}

float powf(float left, float right) {
    return (float) d_pow((double) left, (double) right);
}

float fmodf(float left, float right) {
    return (float) d_fmod((double) left, (double) right);
}

FLOAT_WRAP2(atan2f, d_atan2)
FLOAT_WRAP2(hypotf, d_hypot)
FLOAT_WRAP2(remainderf, d_remainder)

float fdimf(float left, float right) {
    return f_fdim(left, right);
}

float fminf(float left, float right) {
    return f_fmin(left, right);
}

float fmaxf(float left, float right) {
    return f_fmax(left, right);
}

float copysignf(float magnitude, float sign) {
    return f_copysign(magnitude, sign);
}

float nextafterf(float from, float to) {
    return f_nextafter(from, to);
}

float fmaf(float x, float y, float z) {
    return f_fma(x, y, z);
}

float modff(float value, float* integral) {
    return f_modf(value, integral);
}

int ilogbf(float value) {
    return f_ilogb(value);
}

float logbf(float value) {
    return f_logb(value);
}

float scalbnf(float value, int exponent) {
    return f_scalbn(value, exponent);
}

float nanf(const char* tag) {
    (void) tag;

    return float_quiet_nan();
}

/* ------------------------------------------------------------------ */
/* Exported long double functions                                      */
/* ------------------------------------------------------------------ */

long double fabsl(long double value) {
    return ld_abs(value);
}

long double floorl(long double value) {
    return ld_round_mode(value, 1);
}

long double ceill(long double value) {
    return ld_round_mode(value, 2);
}

long double truncl(long double value) {
    return ld_round_mode(value, 3);
}

long int lroundl(long double value) {
    return (long int) roundl(value);
}

long long int llroundl(long double value) {
    return (long long int) roundl(value);
}

long double roundl(long double value) {
    long double truncated = ld_round_mode(value, 3);
    long double fraction  = value - truncated;

    if (fraction >= 0.5L)
        truncated += 1.0L;
    else if (fraction <= -0.5L)
        truncated -= 1.0L;

    return truncated;
}

long double sqrtl(long double value) {
    return ld_sqrt(value);
}

long double sinl(long double value) {
    return ld_sin(value);
}

long double cosl(long double value) {
    return ld_cos(value);
}

long double tanl(long double value) {
    return ld_tan(value);
}

long double expl(long double value) {
    return ld_exp(value);
}

long double logl(long double value) {
    return ld_log(value);
}

long double log2l(long double value) {
    return ld_log2(value);
}

long double powl(long double base, long double exponent) {
    long double result;

    if (exponent == 0.0L || base == 1.0L)
        return 1.0L;

    if (base == 0.0L) {
        if (exponent > 0.0L)
            return 0.0L;

        return __builtin_infl();
    }

    if (base < 0.0L) {
        if (truncl(exponent) != exponent)
            return __builtin_nanl("");

        result = ld_exp(ld_log(-base) * exponent);

        return fmodl(exponent, 2.0L) == 0.0L ? result : -result;
    }

    return ld_exp(ld_log(base) * exponent);
}

long double fmodl(long double numerator, long double denominator) {
    return ld_fmod(numerator, denominator);
}

long double ldexpl(long double value, int exponent) {
    return ld_scalbn_exact(value, exponent);
}

long double frexpl(long double value, int* exponent) {
    return ld_frexp(value, exponent);
}

long double modfl(long double value, long double* integral) {
    return ld_modf(value, integral);
}

long double copysignl(long double magnitude, long double sign) {
    return ld_copysign(magnitude, sign);
}

long double fminl(long double left, long double right) {
    return ld_fmin(left, right);
}

long double fmaxl(long double left, long double right) {
    return ld_fmax(left, right);
}
