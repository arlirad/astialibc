#pragma once

/* Both supported targets evaluate float and double in their own type. */
typedef double double_t;
typedef float  float_t;

#define FP_ILOGB0 (-2147483647 - 1)
#define FP_ILOGBNAN 2147483647

#define HUGE_VAL (__builtin_inf())
#define INFINITY (__builtin_inf())
#define HUGE_VALF (__builtin_inff())
#define HUGE_VALL (__builtin_infl())
#define NAN (__builtin_nan(""))
#define isinf(value) __builtin_isinf(value)
#define isfinite(value) __builtin_isfinite(value)
#define isnan(value) __builtin_isnan(value)
#define signbit(value) __builtin_signbit(value)
#define isnormal(value) __builtin_isnormal(value)
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_NORMAL 2
#define FP_SUBNORMAL 3
#define FP_ZERO 4
#define fpclassify(value) \
    __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, (value))
#define isgreater(left, right) __builtin_isgreater((left), (right))
#define isgreaterequal(left, right) __builtin_isgreaterequal((left), (right))
#define isless(left, right) __builtin_isless((left), (right))
#define islessequal(left, right) __builtin_islessequal((left), (right))
#define islessgreater(left, right) __builtin_islessgreater((left), (right))
#define isunordered(left, right) __builtin_isunordered((left), (right))

#ifdef __cplusplus
extern "C" {
#endif

double fabs(double value);
double floor(double value);
double ceil(double value);
double sqrt(double value);
double pow(double base, double exponent);
double sin(double value);
double cos(double value);
double tan(double value);
double log(double value);
double exp(double value);
double fmod(double numerator, double denominator);
double ldexp(double value, int exponent);
double frexp(double value, int* exponent);
double acos(double value);
double asin(double value);
double atan(double value);
double cosh(double value);
double sinh(double value);
double tanh(double value);
double acosh(double value);
double asinh(double value);
double atanh(double value);
double log10(double value);
double log1p(double value);
double log2(double value);
double exp2(double value);
double logb(double value);
double round(double value);
/* round to an integer type (domain errors are unspecified) */
long int      lround(double value);
long long int llround(double value);
double        trunc(double value);
double        rint(double value);
double        nearbyint(double value);
/* round to an integer type in the current rounding direction */
long int      lrint(double value);
long long int llrint(double value);
double        cbrt(double value);
double        expm1(double value);
double        erf(double value);
double        erfc(double value);
double        lgamma(double value);
double        tgamma(double value);
double        atan2(double left, double right);
double        copysign(double left, double right);
double        fmin(double left, double right);
double        fmax(double left, double right);
double        hypot(double left, double right);
double        fdim(double left, double right);
double        fma(double x, double y, double z);
double        remainder(double left, double right);
double        remquo(double left, double right, int* quotient);
double        nextafter(double left, double right);
double        modf(double value, double* integer);
int           ilogb(double value);
double        scalbn(double value, int exponent);
double        scalbln(double value, long int exponent);

double nan(const char* tag);

float fabsf(float value);
float floorf(float value);
float ceilf(float value);
float sqrtf(float value);
float sinf(float value);
float cosf(float value);
float tanf(float value);
float expf(float value);
float logf(float value);
float powf(float left, float right);
float fmodf(float left, float right);
float frexpf(float value, int* exponent);
float ldexpf(float value, int exponent);
float acosf(float value);
float asinf(float value);
float atanf(float value);
float coshf(float value);
float sinhf(float value);
float tanhf(float value);
float acoshf(float value);
float asinhf(float value);
float atanhf(float value);
float log10f(float value);
float log1pf(float value);
float log2f(float value);
float exp2f(float value);
float logbf(float value);
float roundf(float value);
/* round to an integer type (domain errors are unspecified) */
long int      lroundf(float value);
long long int llroundf(float value);
float         truncf(float value);
float         cbrtf(float value);
float         expm1f(float value);
float         erff(float value);
float         erfcf(float value);
float         lgammaf(float value);
float         tgammaf(float value);
float         atan2f(float left, float right);
float         copysignf(float left, float right);
float         fminf(float left, float right);
float         fmaxf(float left, float right);
float         hypotf(float left, float right);
float         fdimf(float left, float right);
float         fmaf(float x, float y, float z);
float         remainderf(float left, float right);
float         nextafterf(float left, float right);
float         modff(float value, float* integer);
int           ilogbf(float value);
float         scalbnf(float value, int exponent);
long long int llrint(double value);
long long int llrintf(float value);
long long int llrintl(long double value);
long int      lrint(double value);
long int      lrintf(float value);
long int      lrintl(long double value);
float         nearbyintf(float value);
double        nexttoward(double left, long double right);
float         nexttowardf(float left, long double right);
float         remquof(float left, float right, int* quotient);
float         rintf(float value);
float         scalblnf(float value, long int exponent);
float         nanf(const char* tag);

/* long double variants (C99) */
long double fabsl(long double value);
long double floorl(long double value);
long double ceill(long double value);
long double truncl(long double value);
long double roundl(long double value);
/* round to an integer type (domain errors are unspecified) */
long int      lroundl(long double value);
long long int llroundl(long double value);
long double   fmodl(long double numerator, long double denominator);
long double   sqrtl(long double value);
long double   sinl(long double value);
long double   cosl(long double value);
long double   tanl(long double value);
long double   expl(long double value);
long double   logl(long double value);
long double   log2l(long double value);
long double   powl(long double base, long double exponent);
long double   ldexpl(long double value, int exponent);
long double   frexpl(long double value, int* exponent);
long double   modfl(long double value, long double* integer);
long double   copysignl(long double left, long double right);
long double   fminl(long double left, long double right);
long double   fmaxl(long double left, long double right);
long double   acosl(long double value);
long double   asinl(long double value);
long double   atanl(long double value);
long double   atan2l(long double left, long double right);
long double   coshl(long double value);
long double   sinhl(long double value);
long double   tanhl(long double value);
long double   acoshl(long double value);
long double   asinhl(long double value);
long double   atanhl(long double value);
long double   cbrtl(long double value);
long double   erfl(long double value);
long double   erfcl(long double value);
long double   exp2l(long double value);
long double   expm1l(long double value);
long double   fdiml(long double left, long double right);
long double   fmal(long double x, long double y, long double z);
long double   hypotl(long double left, long double right);
long double   ilogbl(long double value);
long double   lgammal(long double value);
long long int  llrintl(long double value);
long double   log10l(long double value);
long double   log1pl(long double value);
long double   logbl(long double value);
long int      lrintl(long double value);
long double   nearbyintl(long double value);
long double   nextafterl(long double left, long double right);
long double   nexttowardl(long double left, long double right);
long double   remainderl(long double left, long double right);
long double   remquol(long double left, long double right, int* quotient);
long double   rintl(long double value);
long double   scalbnl(long double value, int exponent);
long double   scalblnl(long double value, long int exponent);
long double   tgammal(long double value);
long double   nanl(const char* tag);

#ifdef __cplusplus
}
#endif
