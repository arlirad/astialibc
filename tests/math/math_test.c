/*
 * Reference-value tests for <math.h>.
 *
 * The expected values are literals generated once with Python's math
 * module.  Hex float literals are exact, so integral and exactly
 * rounded results (floor, ceil, trunc, round, fmod, remainder, sqrt,
 * ldexp, frexp, modf) are compared bit for bit; everything else is
 * compared at 1e-12 relative tolerance for double and 1e-5 for float,
 * with a small absolute floor for results that are legitimately near
 * zero (sin(pi), lgamma(1)).  Inputs are read through volatile
 * objects and the test is built with -fno-builtin, so a call can
 * never be folded or replaced by a host builtin.
 */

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

static uint32_t bits_of_float(float value) {
    uint32_t bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static int close_double(const char* name, size_t index, double got,
                        double expected, double tolerance) {
    double difference;
    double scale;

    if (isnan(expected)) {
        if (!isnan(got)) {
            printf("%s[%zu]: got %a expected NaN\n", name, index,
                   got);
        }
        return isnan(got);
    }
    if (isinf(expected)) {
        if (got != expected) {
            printf("%s[%zu]: got %a expected %a\n", name, index,
                   got, expected);
        }
        return got == expected;
    }
    if (got == expected) {
        return 1;
    }
    difference = got - expected;
    if (difference < 0.0) {
        difference = -difference;
    }
    scale = expected < 0.0 ? -expected : expected;
    if (difference <= tolerance * scale || difference <= 1e-15) {
        return 1;
    }
    printf("%s[%zu]: got %a expected %a\n", name, index, got,
           expected);
    return 0;
}

static int close_float(const char* name, size_t index, float got,
                       float expected, float tolerance) {
    float difference;
    float scale;

    if (isnan(expected)) {
        if (!isnan(got)) {
            printf("%s[%zu]: got %a expected NaN\n", name, index,
                   (double) got);
        }
        return isnan(got);
    }
    if (isinf(expected)) {
        if (got != expected) {
            printf("%s[%zu]: got %a expected %a\n", name, index,
                   (double) got, (double) expected);
        }
        return got == expected;
    }
    if (got == expected) {
        return 1;
    }
    difference = got - expected;
    if (difference < 0.0f) {
        difference = -difference;
    }
    scale = expected < 0.0f ? -expected : expected;
    if (difference <= tolerance * scale || difference <= 1e-6f) {
        return 1;
    }
    printf("%s[%zu]: got %a expected %a\n", name, index,
           (double) got, (double) expected);
    return 0;
}

static int close_long_double(const char* name, size_t index,
                             long double got, long double expected,
                             long double tolerance) {
    long double difference;
    long double scale;

    if (isnan(expected)) {
        if (!isnan(got)) {
            printf("%s[%zu]: got %La expected NaN\n", name, index,
                   got);
        }
        return isnan(got);
    }
    if (isinf(expected)) {
        if (got != expected) {
            printf("%s[%zu]: got %La expected %La\n", name, index,
                   got, expected);
        }
        return got == expected;
    }
    if (got == expected) {
        return 1;
    }
    difference = got - expected;
    if (difference < 0.0L) {
        difference = -difference;
    }
    scale = expected < 0.0L ? -expected : expected;
    if (difference <= tolerance * scale || difference <= 1e-15L) {
        return 1;
    }
    printf("%s[%zu]: got %La expected %La\n", name, index, got,
           expected);
    return 0;
}

static int exact_double(const char* name, size_t index, double got,
                        double expected) {
    if (bits_of_double(got) == bits_of_double(expected)) {
        return 1;
    }
    printf("%s[%zu]: got %a expected %a\n", name, index, got,
           expected);
    return 0;
}

static int exact_float(const char* name, size_t index, float got,
                       float expected) {
    if (bits_of_float(got) == bits_of_float(expected)) {
        return 1;
    }
    printf("%s[%zu]: got %a expected %a\n", name, index,
           (double) got, (double) expected);
    return 0;
}

#define CHECK_TABLE(call, function, inputs, expected, tolerance) \
    do { \
        size_t index_; \
        for (index_ = 0; \
             index_ < sizeof (inputs) / sizeof (inputs)[0]; index_++) { \
            volatile double input_ = (inputs)[index_]; \
            if (!close_double(#function, index_, (call)(input_), \
                              (expected)[index_], (tolerance))) { \
                failures++; \
            } \
        } \
    } while (0)

#define CHECK_TABLE_EXACT(call, function, inputs, expected) \
    do { \
        size_t index_; \
        for (index_ = 0; \
             index_ < sizeof (inputs) / sizeof (inputs)[0]; index_++) { \
            volatile double input_ = (inputs)[index_]; \
            if (!exact_double(#function, index_, (call)(input_), \
                              (expected)[index_])) { \
                failures++; \
            } \
        } \
    } while (0)

#define CHECK_PAIRS(call, function, xs, ys, expected, tolerance) \
    do { \
        size_t index_; \
        for (index_ = 0; index_ < sizeof (xs) / sizeof (xs)[0]; \
             index_++) { \
            volatile double left_ = (xs)[index_]; \
            volatile double right_ = (ys)[index_]; \
            if (!close_double(#function, index_, \
                              (call)(left_, right_), \
                              (expected)[index_], (tolerance))) { \
                failures++; \
            } \
        } \
    } while (0)

#define CHECK_PAIRS_EXACT(call, function, xs, ys, expected) \
    do { \
        size_t index_; \
        for (index_ = 0; index_ < sizeof (xs) / sizeof (xs)[0]; \
             index_++) { \
            volatile double left_ = (xs)[index_]; \
            volatile double right_ = (ys)[index_]; \
            if (!exact_double(#function, index_, \
                              (call)(left_, right_), \
                              (expected)[index_])) { \
                failures++; \
            } \
        } \
    } while (0)

static void expect_double(const char* what, double got, double expected) {
    if (isnan(expected) ? !isnan(got)
                        : bits_of_double(got) != bits_of_double(expected)) {
        printf("%s: got %a expected %a\n", what, got, expected);
        failures++;
    }
}

static void expect_float(const char* what, float got, float expected) {
    if (isnan(expected) ? !isnan(got)
                        : bits_of_float(got) != bits_of_float(expected)) {
        printf("%s: got %a expected %a\n", what, (double) got,
               (double) expected);
        failures++;
    }
}

static void expect_ld(const char* what, long double got,
                      long double expected) {
    int matches;

    if (isnan(expected)) {
        matches = isnan(got);
    } else if (got != expected) {
        matches = 0;
    } else if (got == 0.0L) {
        matches = (1.0L / got < 0.0L) == (1.0L / expected < 0.0L);
    } else {
        matches = 1;
    }
    if (!matches) {
        printf("%s: got %La expected %La\n", what, got, expected);
        failures++;
    }
}

static void expect_int(const char* what, int got, int expected) {
    if (got != expected) {
        printf("%s: got %d expected %d\n", what, got, expected);
        failures++;
    }
}

/* ---------------------------------------------------------------- */
/* Reference tables (generated with Python's math module)            */
/* ---------------------------------------------------------------- */

static const double fabs_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double fabs_expected[] = {
    0x1.7e43c8800759cp+996, 0x1.249ad2594c37dp+332, 0x1.2a05f20000000p+33,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.f440000000000p+9,
    0x1.9000000000000p+6, 0x1.4000000000000p+3, 0x1.d99999999999ap+1,
    0x1.8000000000000p+1, 0x1.4000000000000p+1, 0x1.0000000000000p+1,
    0x1.8000000000000p+0, 0x1.0000000000000p+0, 0x1.8000000000000p-1,
    0x1.0000000000000p-1, 0x1.0000000000000p-2, 0x1.999999999999ap-4,
    0x1.5798ee2308c3ap-27, 0x1.56e1fc2f8f359p-997, 0x0.0000000000001p-1022,
    0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997,
    0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4, 0x1.0000000000000p-2,
    0x1.0000000000000p-1, 0x1.8000000000000p-1, 0x1.0000000000000p+0,
    0x1.8000000000000p+0, 0x1.0000000000000p+1, 0x1.4000000000000p+1,
    0x1.8000000000000p+1, 0x1.d99999999999ap+1, 0x1.4000000000000p+3,
    0x1.9000000000000p+6, 0x1.f440000000000p+9, 0x1.81cd6c8b43958p+13,
    0x1.e848000000000p+19, 0x1.2a05f20000000p+33, 0x1.249ad2594c37dp+332,
    0x1.7e43c8800759cp+996,
};

static const double cbrt_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double cbrt_expected[] = {
    -0x1.249ad2594c37dp+332, -0x1.a8e327ba6c9c9p+110, -0x1.0d4de8fb11dadp+11,
    -0x1.71caec6430a06p+4, -0x1.9000000000000p+6, -0x1.400da6abc3915p+3,
    -0x1.290fca9c761f7p+2, -0x1.13c484138704ep+1, -0x1.8bf33eb6b7487p+0,
    -0x1.7137449123ef6p+0, -0x1.5b7209557b0edp+0, -0x1.428a2f98d728cp+0,
    -0x1.250bfe1b082f4p+0, -0x1.0000000000000p+0, -0x1.d12ed0af1a27ep-1,
    -0x1.965fea53d6e3dp-1, -0x1.428a2f98d728bp-1, -0x1.db4c7760bcff2p-2,
    -0x1.1a62d511f2b53p-9, -0x1.bff2ee48e0530p-333, -0x1.fffffffffffffp-359,
    -0x0.0p+0, 0x0.0p+0, 0x1.fffffffffffffp-359, 0x1.bff2ee48e0530p-333,
    0x1.1a62d511f2b53p-9, 0x1.db4c7760bcff2p-2, 0x1.428a2f98d728bp-1,
    0x1.965fea53d6e3dp-1, 0x1.d12ed0af1a27ep-1, 0x1.0000000000000p+0,
    0x1.250bfe1b082f4p+0, 0x1.428a2f98d728cp+0, 0x1.5b7209557b0edp+0,
    0x1.7137449123ef6p+0, 0x1.8bf33eb6b7487p+0, 0x1.13c484138704ep+1,
    0x1.290fca9c761f7p+2, 0x1.400da6abc3915p+3, 0x1.71caec6430a06p+4,
    0x1.9000000000000p+6, 0x1.0d4de8fb11dadp+11, 0x1.a8e327ba6c9c9p+110,
    0x1.249ad2594c37dp+332,
};

static const double atan_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double atan_expected[] = {
    -0x1.921fb54442d18p+0, -0x1.921fb54442d18p+0, -0x1.921fb543d4de0p+0,
    -0x1.921a664fe1dc4p+0, -0x1.921fa47d4b30dp+0, -0x1.91de3470ce120p+0,
    -0x1.8f905eb2def22p+0, -0x1.789bd2c160054p+0, -0x1.4e8c94dbf54e5p+0,
    -0x1.3fc176b7a8560p+0, -0x1.30b6d796a4da8p+0, -0x1.1b6e192ebbe44p+0,
    -0x1.f730bd281f69bp-1, -0x1.921fb54442d18p-1, -0x1.4978fa3269ee1p-1,
    -0x1.dac670561bb4fp-2, -0x1.f5b75f92c80ddp-3, -0x1.983e282e2cc4dp-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.983e282e2cc4dp-4,
    0x1.f5b75f92c80ddp-3, 0x1.dac670561bb4fp-2, 0x1.4978fa3269ee1p-1,
    0x1.921fb54442d18p-1, 0x1.f730bd281f69bp-1, 0x1.1b6e192ebbe44p+0,
    0x1.30b6d796a4da8p+0, 0x1.3fc176b7a8560p+0, 0x1.4e8c94dbf54e5p+0,
    0x1.789bd2c160054p+0, 0x1.8f905eb2def22p+0, 0x1.91de3470ce120p+0,
    0x1.921a664fe1dc4p+0, 0x1.921fa47d4b30dp+0, 0x1.921fb543d4de0p+0,
    0x1.921fb54442d18p+0, 0x1.921fb54442d18p+0,
};

static const double sinh_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double sinh_expected[] = {
    -INFINITY, -INFINITY, -INFINITY, -INFINITY, -INFINITY, -INFINITY,
    -0x1.3494a9b171bf5p+143, -0x1.5829dced69992p+13, -0x1.4361720f61b9fp+4,
    -0x1.40926e70949aep+3, -0x1.83368cdb0b6d3p+2, -0x1.d03cf63b6e19fp+1,
    -0x1.108c3aabd6a60p+1, -0x1.2cd9fc44eb982p+0, -0x1.a506b2dd3c690p-1,
    -0x1.0acd00fe63b97p-1, -0x1.02accd9d08102p-2, -0x1.9a487337b59b3p-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.9a487337b59b3p-4,
    0x1.02accd9d08102p-2, 0x1.0acd00fe63b97p-1, 0x1.a506b2dd3c690p-1,
    0x1.2cd9fc44eb982p+0, 0x1.108c3aabd6a60p+1, 0x1.d03cf63b6e19fp+1,
    0x1.83368cdb0b6d3p+2, 0x1.40926e70949aep+3, 0x1.4361720f61b9fp+4,
    0x1.5829dced69992p+13, 0x1.3494a9b171bf5p+143, INFINITY, INFINITY,
    INFINITY, INFINITY, INFINITY, INFINITY,
};

static const double cosh_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double cosh_expected[] = {
    INFINITY, INFINITY, INFINITY, INFINITY, INFINITY, INFINITY,
    0x1.3494a9b171bf5p+143, 0x1.5829dd053712dp+13, 0x1.43c6b68e7bd63p+4,
    0x1.422a497d6185ep+3, 0x1.88776e4b30aa3p+2, 0x1.e18fa0df2d9bcp+1,
    0x1.2d1bc21e22022p+1, 0x1.8b07551d9f550p+0, 0x1.4b705d1e5d6a8p+0,
    0x1.20ac1862ae8d0p+0, 0x1.080ab05ca6146p+0, 0x1.0147f40224b38p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0147f40224b38p+0,
    0x1.080ab05ca6146p+0, 0x1.20ac1862ae8d0p+0, 0x1.4b705d1e5d6a8p+0,
    0x1.8b07551d9f550p+0, 0x1.2d1bc21e22022p+1, 0x1.e18fa0df2d9bcp+1,
    0x1.88776e4b30aa3p+2, 0x1.422a497d6185ep+3, 0x1.43c6b68e7bd63p+4,
    0x1.5829dd053712dp+13, 0x1.3494a9b171bf5p+143, INFINITY, INFINITY,
    INFINITY, INFINITY, INFINITY, INFINITY,
};

static const double tanh_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double tanh_expected[] = {
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.ffffffdc96f35p-1, -0x1.ff5fdc948488cp-1,
    -0x1.fd77d111a0b00p-1, -0x1.f9258260a71c2p-1, -0x1.ed9505e1bc3d4p-1,
    -0x1.cf6f9786df577p-1, -0x1.85efab514f394p-1, -0x1.45323e552f228p-1,
    -0x1.d9353d7568af3p-2, -0x1.f597ea69a1c86p-3, -0x1.983d7795f413ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.983d7795f413ap-4,
    0x1.f597ea69a1c86p-3, 0x1.d9353d7568af3p-2, 0x1.45323e552f228p-1,
    0x1.85efab514f394p-1, 0x1.cf6f9786df577p-1, 0x1.ed9505e1bc3d4p-1,
    0x1.f9258260a71c2p-1, 0x1.fd77d111a0b00p-1, 0x1.ff5fdc948488cp-1,
    0x1.ffffffdc96f35p-1, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0,
};

static const double erf_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double erf_expected[] = {
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.fffffa642eefcp-1,
    -0x1.fffd1ac4135f9p-1, -0x1.ffcaa8f4c9beap-1, -0x1.fd9ae142795e3p-1,
    -0x1.eea5557137ae0p-1, -0x1.af767a741088bp-1, -0x1.6c1c9759d0e5fp-1,
    -0x1.0a7ef5c18edd2p-1, -0x1.1af54e232d609p-2, -0x1.cca5ea24fb334p-4,
    -0x1.83b547fb79514p-27, -0x1.82e6d98711d3ap-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.82e6d98711d3ap-997, 0x1.83b547fb79514p-27, 0x1.cca5ea24fb334p-4,
    0x1.1af54e232d609p-2, 0x1.0a7ef5c18edd2p-1, 0x1.6c1c9759d0e5fp-1,
    0x1.af767a741088bp-1, 0x1.eea5557137ae0p-1, 0x1.fd9ae142795e3p-1,
    0x1.ffcaa8f4c9beap-1, 0x1.fffd1ac4135f9p-1, 0x1.fffffa642eefcp-1,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0,
};

static const double erfc_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double erfc_expected[] = {
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x1.0000000000000p+1,
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x1.0000000000000p+1,
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x1.fffffd321777ep+0,
    0x1.fffe8d6209afdp+0, 0x1.ffe5547a64df5p+0, 0x1.fecd70a13caf2p+0,
    0x1.f752aab89bd70p+0, 0x1.d7bb3d3a08445p+0, 0x1.b60e4bace8730p+0,
    0x1.853f7ae0c76e9p+0, 0x1.46bd5388cb582p+0, 0x1.1cca5ea24fb33p+0,
    0x1.0000003076a90p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.ffffff9f12ae0p-1, 0x1.c66b42bb60999p-1,
    0x1.728558ee694fcp-1, 0x1.eb02147ce245cp-2, 0x1.27c6d14c5e341p-2,
    0x1.4226162fbddd5p-3, 0x1.15aaa8ec85205p-5, 0x1.328f5ec350e67p-8,
    0x1.aab859b20ac9ep-12, 0x1.729df6503422ap-16, 0x1.66f44410e9e91p-23,
    0x1.7d8a7f2a8a2d0p-149, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x0.0p+0, 0x0.0p+0,
};

static const double exp_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double exp_expected[] = {
    0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x1.a8c1f14e2af5dp-145, 0x1.7cd79b5647c9bp-15, 0x1.9511fc6871044p-6,
    0x1.97db0ccceb0afp-5, 0x1.50385c094f425p-4, 0x1.152aaa3bf81ccp-3,
    0x1.c8f87724b5c1dp-3, 0x1.78b56362cef38p-2, 0x1.e3b40ebefcd7ep-2,
    0x1.368b2fc6f960ap-1, 0x1.8ebef9eac820bp-1, 0x1.cf46d99d52b3ap-1,
    0x1.ffffffaa19c48p-1, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000002af31dcp+0, 0x1.1aec7b35a00d4p+0,
    0x1.48b5e3c3e8186p+0, 0x1.a61298e1e069cp+0, 0x1.0ef9db467dcf8p+1,
    0x1.5bf0a8b145769p+1, 0x1.1ed3fe64fc541p+2, 0x1.d8e64b8d4ddaep+2,
    0x1.85d6fd931e0bbp+3, 0x1.415e5bf6fb106p+4, 0x1.4394144eeec81p+5,
    0x1.5829dcf950560p+14, 0x1.3494a9b171bf5p+144, INFINITY, INFINITY,
    INFINITY, INFINITY, INFINITY, INFINITY,
};

static const double expm1_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double expm1_expected[] = {
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.fffa0ca192a6ep-1, -0x1.f357701cbc77ep-1,
    -0x1.e6824f33314f5p-1, -0x1.d5f8f47ed617cp-1, -0x1.bab5557101f8dp-1,
    -0x1.8dc1e236d28f9p-1, -0x1.43a54e4e98864p-1, -0x1.0e25f8a081941p-1,
    -0x1.92e9a0720d3ecp-2, -0x1.c5041854df7d4p-3, -0x1.85c933156a62cp-4,
    -0x1.5798ee0636111p-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee3fdb764p-27, 0x1.aec7b35a00d3ap-4,
    0x1.22d78f0fa061ap-2, 0x1.4c2531c3c0d38p-1, 0x1.1df3b68cfb9f0p+0,
    0x1.b7e151628aed2p+0, 0x1.bda7fcc9f8a83p+1, 0x1.98e64b8d4ddaep+2,
    0x1.65d6fd931e0bbp+3, 0x1.315e5bf6fb106p+4, 0x1.3b94144eeec81p+5,
    0x1.5825dcf950560p+14, 0x1.3494a9b171bf5p+144, INFINITY, INFINITY,
    INFINITY, INFINITY, INFINITY, INFINITY,
};

static const double log1p_input[] = {
    -0x1.8000000000000p-1, -0x1.0000000000000p-1, -0x1.0000000000000p-2,
    -0x1.999999999999ap-4, -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double log1p_expected[] = {
    -0x1.62e42fefa39efp+0, -0x1.62e42fefa39efp-1, -0x1.269621134db92p-2,
    -0x1.af8e8210a415ep-4, -0x1.5798ee3fdb764p-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee0636111p-27, 0x1.8663f793c46c7p-4,
    0x1.c8ff7c79a9a22p-3, 0x1.9f323ecbf984cp-2, 0x1.1e85f5e7040d0p-1,
    0x1.62e42fefa39efp-1, 0x1.d5240f0e0e078p-1, 0x1.193ea7aad030ap+0,
    0x1.40b512eb53d60p+0, 0x1.62e42fefa39efp+0, 0x1.8c2d0e7b73742p+0,
    0x1.32ee3b77f374cp+1, 0x1.275e2271bba31p+2, 0x1.ba313856fba33p+2,
    0x1.2d79ff745b2fdp+3, 0x1.ba18abb1dedc8p+3, 0x1.7069e2aa3184ep+4,
    0x1.cc845b54b54f2p+7, 0x1.5963447f87fb5p+9,
};

static const double floor_input[] = {
    0x1.0000000000000p-1, -0x1.0000000000000p-1, 0x1.8000000000000p+0,
    -0x1.8000000000000p+0, 0x1.4000000000000p+1, -0x1.4000000000000p+1,
    0x1.c000000000000p+1, -0x1.c000000000000p+1, 0x1.2000000000000p+2,
    -0x1.2000000000000p+2, 0x1.fffffffffffffp-2, -0x1.fffffffffffffp-2,
    0x1.fffffffffffffp+0, -0x1.fffffffffffffp+0, 0x1.fffffffffffffp+51,
    -0x1.fffffffffffffp+51, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.9100000000000p+6, -0x1.5798ee2308c3ap-27,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.5798ee2308c3ap-27, 0x1.9100000000000p+6, 0x1.81cd6c8b43958p+13,
    0x1.2a05f20000000p+33, 0x1.7e43c8800759cp+996,
};
static const double floor_expected[] = {
    0x0.0p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+1, 0x1.0000000000000p+1, -0x1.8000000000000p+1,
    0x1.8000000000000p+1, -0x1.0000000000000p+2, 0x1.0000000000000p+2,
    -0x1.4000000000000p+2, 0x0.0p+0, -0x1.0000000000000p+0,
    0x1.0000000000000p+0, -0x1.0000000000000p+1, 0x1.ffffffffffffep+51,
    -0x1.0000000000000p+52, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81d0000000000p+13, -0x1.9400000000000p+6, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x1.9000000000000p+6, 0x1.81c8000000000p+13, 0x1.2a05f20000000p+33,
    0x1.7e43c8800759cp+996,
};

static const double ceil_input[] = {
    0x1.0000000000000p-1, -0x1.0000000000000p-1, 0x1.8000000000000p+0,
    -0x1.8000000000000p+0, 0x1.4000000000000p+1, -0x1.4000000000000p+1,
    0x1.c000000000000p+1, -0x1.c000000000000p+1, 0x1.2000000000000p+2,
    -0x1.2000000000000p+2, 0x1.fffffffffffffp-2, -0x1.fffffffffffffp-2,
    0x1.fffffffffffffp+0, -0x1.fffffffffffffp+0, 0x1.fffffffffffffp+51,
    -0x1.fffffffffffffp+51, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.9100000000000p+6, -0x1.5798ee2308c3ap-27,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.5798ee2308c3ap-27, 0x1.9100000000000p+6, 0x1.81cd6c8b43958p+13,
    0x1.2a05f20000000p+33, 0x1.7e43c8800759cp+996,
};
static const double ceil_expected[] = {
    0x1.0000000000000p+0, -0x0.0p+0, 0x1.0000000000000p+1,
    -0x1.0000000000000p+0, 0x1.8000000000000p+1, -0x1.0000000000000p+1,
    0x1.0000000000000p+2, -0x1.8000000000000p+1, 0x1.4000000000000p+2,
    -0x1.0000000000000p+2, 0x1.0000000000000p+0, -0x0.0p+0,
    0x1.0000000000000p+1, -0x1.0000000000000p+0, 0x1.0000000000000p+52,
    -0x1.ffffffffffffep+51, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81c8000000000p+13, -0x1.9000000000000p+6, -0x0.0p+0, -0x0.0p+0,
    -0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.9400000000000p+6, 0x1.81d0000000000p+13, 0x1.2a05f20000000p+33,
    0x1.7e43c8800759cp+996,
};

static const double trunc_input[] = {
    0x1.0000000000000p-1, -0x1.0000000000000p-1, 0x1.8000000000000p+0,
    -0x1.8000000000000p+0, 0x1.4000000000000p+1, -0x1.4000000000000p+1,
    0x1.c000000000000p+1, -0x1.c000000000000p+1, 0x1.2000000000000p+2,
    -0x1.2000000000000p+2, 0x1.fffffffffffffp-2, -0x1.fffffffffffffp-2,
    0x1.fffffffffffffp+0, -0x1.fffffffffffffp+0, 0x1.fffffffffffffp+51,
    -0x1.fffffffffffffp+51, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.9100000000000p+6, -0x1.5798ee2308c3ap-27,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.5798ee2308c3ap-27, 0x1.9100000000000p+6, 0x1.81cd6c8b43958p+13,
    0x1.2a05f20000000p+33, 0x1.7e43c8800759cp+996,
};
static const double trunc_expected[] = {
    0x0.0p+0, -0x0.0p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.0000000000000p+1, -0x1.0000000000000p+1, 0x1.8000000000000p+1,
    -0x1.8000000000000p+1, 0x1.0000000000000p+2, -0x1.0000000000000p+2,
    0x0.0p+0, -0x0.0p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.ffffffffffffep+51, -0x1.ffffffffffffep+51, 0x1.0000000000000p+52,
    -0x1.0000000000000p+52, 0x1.0000000000002p+52, -0x1.0000000000002p+52,
    0x1.fffffffffffffp+52, -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996,
    -0x1.2a05f20000000p+33, -0x1.81c8000000000p+13, -0x1.9000000000000p+6,
    -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x1.9000000000000p+6, 0x1.81c8000000000p+13, 0x1.2a05f20000000p+33,
    0x1.7e43c8800759cp+996,
};

static const double round_input[] = {
    0x1.0000000000000p-1, -0x1.0000000000000p-1, 0x1.8000000000000p+0,
    -0x1.8000000000000p+0, 0x1.4000000000000p+1, -0x1.4000000000000p+1,
    0x1.c000000000000p+1, -0x1.c000000000000p+1, 0x1.2000000000000p+2,
    -0x1.2000000000000p+2, 0x1.fffffffffffffp-2, -0x1.fffffffffffffp-2,
    0x1.fffffffffffffp+0, -0x1.fffffffffffffp+0, 0x1.fffffffffffffp+51,
    -0x1.fffffffffffffp+51, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000002p+52, -0x1.0000000000002p+52, 0x1.fffffffffffffp+52,
    -0x1.fffffffffffffp+52, -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.9100000000000p+6, -0x1.5798ee2308c3ap-27,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.5798ee2308c3ap-27, 0x1.9100000000000p+6, 0x1.81cd6c8b43958p+13,
    0x1.2a05f20000000p+33, 0x1.7e43c8800759cp+996,
};
static const double round_expected[] = {
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+1,
    -0x1.0000000000000p+1, 0x1.8000000000000p+1, -0x1.8000000000000p+1,
    0x1.0000000000000p+2, -0x1.0000000000000p+2, 0x1.4000000000000p+2,
    -0x1.4000000000000p+2, 0x0.0p+0, -0x0.0p+0, 0x1.0000000000000p+1,
    -0x1.0000000000000p+1, 0x1.0000000000000p+52, -0x1.0000000000000p+52,
    0x1.0000000000000p+52, -0x1.0000000000000p+52, 0x1.0000000000002p+52,
    -0x1.0000000000002p+52, 0x1.fffffffffffffp+52, -0x1.fffffffffffffp+52,
    -0x1.7e43c8800759cp+996, -0x1.2a05f20000000p+33, -0x1.81d0000000000p+13,
    -0x1.9000000000000p+6, -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, 0x0.0p+0,
    0x0.0p+0, 0x0.0p+0, 0x1.9000000000000p+6, 0x1.81d0000000000p+13,
    0x1.2a05f20000000p+33, 0x1.7e43c8800759cp+996,
};

static const double sin_input[] = {
    -0x1.e848000000000p+19, -0x1.81cd6c8b43958p+13, -0x1.f400000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f400000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19,
};
static const double sin_expected[] = {
    0x1.6664b2568d867p-2, 0x1.687d5890974a5p-1, -0x1.a75cc150a206bp-1,
    0x1.03425b78c4db8p-1, 0x1.1689ef5f34f52p-1, 0x1.0f46aec2e1b41p-1,
    -0x1.210386db6d55bp-3, -0x1.326af0dcfcab1p-1, -0x1.d18f6ead1b446p-1,
    -0x1.feb7a9b2c6d8bp-1, -0x1.aed548f090ceep-1, -0x1.5cffc16bf8f0dp-1,
    -0x1.eaee8744b05f0p-2, -0x1.faaeed4f31577p-3, -0x1.98eaecb8bcb2cp-4,
    -0x1.5798ee2308c3ap-27, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.5798ee2308c3ap-27, 0x1.98eaecb8bcb2cp-4,
    0x1.faaeed4f31577p-3, 0x1.eaee8744b05f0p-2, 0x1.5cffc16bf8f0dp-1,
    0x1.aed548f090ceep-1, 0x1.feb7a9b2c6d8bp-1, 0x1.d18f6ead1b446p-1,
    0x1.326af0dcfcab1p-1, 0x1.210386db6d55bp-3, -0x1.0f46aec2e1b41p-1,
    -0x1.1689ef5f34f52p-1, -0x1.03425b78c4db8p-1, 0x1.a75cc150a206bp-1,
    -0x1.687d5890974a5p-1, -0x1.6664b2568d867p-2,
};

static const double cos_input[] = {
    -0x1.e848000000000p+19, -0x1.81cd6c8b43958p+13, -0x1.f400000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f400000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19,
};
static const double cos_expected[] = {
    0x1.df9df9906d32cp-1, 0x1.6b94c3bbe24b8p-1, 0x1.1ff026793f1bbp-1,
    0x1.b981dbf665fdfp-1, -0x1.ad9ac890c6b1fp-1, -0x1.b23a2ad7dd937p-1,
    -0x1.fae04be85e5d2p-1, -0x1.9a2f7ef858b7dp-1, -0x1.aa22657537205p-2,
    0x1.21bd54fc5f9a7p-4, 0x1.14a280fb5068cp-1, 0x1.769fec655211fp-1,
    0x1.c1528065b7d50p-1, 0x1.f01549f7deea1p-1, 0x1.fd712f9a817c1p-1,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.fd712f9a817c1p-1, 0x1.f01549f7deea1p-1, 0x1.c1528065b7d50p-1,
    0x1.769fec655211fp-1, 0x1.14a280fb5068cp-1, 0x1.21bd54fc5f9a7p-4,
    -0x1.aa22657537205p-2, -0x1.9a2f7ef858b7dp-1, -0x1.fae04be85e5d2p-1,
    -0x1.b23a2ad7dd937p-1, -0x1.ad9ac890c6b1fp-1, 0x1.b981dbf665fdfp-1,
    0x1.1ff026793f1bbp-1, 0x1.6b94c3bbe24b8p-1, 0x1.df9df9906d32cp-1,
};

static const double tan_input[] = {
    -0x1.e848000000000p+19, -0x1.81cd6c8b43958p+13, -0x1.f400000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f400000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19,
};
static const double tan_expected[] = {
    0x1.7e9768ab734c0p-2, 0x1.fba5836323a4ep-1, -0x1.786729f34311ap+0,
    0x1.2ca74d62b5d38p-1, -0x1.4bf5f34be3782p-1, -0x1.3fdd037da3554p-1,
    0x1.23ef71254b86fp-3, 0x1.7e79b4e00bb15p-1, 0x1.17af62e0950f8p+1,
    -0x1.c33ed50b88777p+3, -0x1.8eb245cbee3a6p+0, -0x1.dcfa36110eeecp-1,
    -0x1.17b4f5bf3474ap-1, -0x1.05785a43c4c56p-2, -0x1.9af8877430b80p-4,
    -0x1.5798ee2308c3ap-27, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.5798ee2308c3ap-27, 0x1.9af8877430b80p-4,
    0x1.05785a43c4c56p-2, 0x1.17b4f5bf3474ap-1, 0x1.dcfa36110eeecp-1,
    0x1.8eb245cbee3a6p+0, 0x1.c33ed50b88777p+3, -0x1.17af62e0950f8p+1,
    -0x1.7e79b4e00bb15p-1, -0x1.23ef71254b86fp-3, 0x1.3fdd037da3554p-1,
    0x1.4bf5f34be3782p-1, -0x1.2ca74d62b5d38p-1, 0x1.786729f34311ap+0,
    -0x1.fba5836323a4ep-1, -0x1.7e9768ab734c0p-2,
};

static const double sqrt_input[] = {
    0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997, 0x1.b7cdfd9d7bdbbp-34,
    0x1.999999999999ap-4, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.0000000000000p+0, 0x1.0000000000001p+0,
    0x1.8000000000000p+0, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double sqrt_expected[] = {
    0x1.0000000000000p-537, 0x1.a2fe76a3f9475p-499, 0x1.4f8b588e368f1p-17,
    0x1.43d136248490fp-2, 0x1.0000000000000p-1, 0x1.6a09e667f3bcdp-1,
    0x1.bb67ae8584caap-1, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.3988e1409212ep+0, 0x1.6a09e667f3bcdp+0, 0x1.bb67ae8584caap+0,
    0x1.94c583ada5b53p+1, 0x1.4000000000000p+3, 0x1.fa17454877f67p+4,
    0x1.bc71c5eab9ed8p+6, 0x1.f400000000000p+9, 0x1.86a0000000000p+16,
    0x1.11b0ec57e649ap+166, 0x1.38d352e5096afp+498,
};

static const double log_input[] = {
    0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997, 0x1.b7cdfd9d7bdbbp-34,
    0x1.999999999999ap-4, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.0000000000000p+0, 0x1.0000000000001p+0,
    0x1.8000000000000p+0, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double log_expected[] = {
    -0x1.74385446d71c3p+9, -0x1.5963447f87fb5p+9, -0x1.7069e2aa2aa5bp+4,
    -0x1.26bb1bbb55515p+1, -0x1.62e42fefa39efp+0, -0x1.62e42fefa39efp-1,
    -0x1.269621134db92p-2, 0x0.0p+0, 0x1.fffffffffffffp-53,
    0x1.9f323ecbf984cp-2, 0x1.62e42fefa39efp-1, 0x1.193ea7aad030bp+0,
    0x1.26bb1bbb55516p+1, 0x1.26bb1bbb55516p+2, 0x1.ba20da39bd28cp+2,
    0x1.2d79559791e31p+3, 0x1.ba18a998fffa0p+3, 0x1.7069e2aa2aa5bp+4,
    0x1.cc845b54b54f2p+7, 0x1.5963447f87fb5p+9,
};

static const double log2_input[] = {
    0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997, 0x1.b7cdfd9d7bdbbp-34,
    0x1.999999999999ap-4, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.0000000000000p+0, 0x1.0000000000001p+0,
    0x1.8000000000000p+0, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double log2_expected[] = {
    -0x1.0c80000000000p+10, -0x1.f24a09f1a8b89p+9, -0x1.09c1165ec0627p+5,
    -0x1.a934f0979a371p+1, -0x1.0000000000000p+1, -0x1.0000000000000p+0,
    -0x1.a8ff971810a5ep-2, 0x0.0p+0, 0x1.71547652b82fdp-52,
    0x1.2b803473f7ad1p-1, 0x1.0000000000000p+0, 0x1.95c01a39fbd68p+0,
    0x1.a934f0979a371p+1, 0x1.a934f0979a371p+2, 0x1.3eed9cd76ae85p+3,
    0x1.b2ef5b86e63d0p+3, 0x1.3ee7b471b3a95p+4, 0x1.09c1165ec0627p+5,
    0x1.4c315bf6707b1p+8, 0x1.f24a09f1a8b89p+9,
};

static const double log10_input[] = {
    0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997, 0x1.b7cdfd9d7bdbbp-34,
    0x1.999999999999ap-4, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.0000000000000p+0, 0x1.0000000000001p+0,
    0x1.8000000000000p+0, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double log10_expected[] = {
    -0x1.434e6420f4374p+8, -0x1.2c00000000000p+8, -0x1.4000000000000p+3,
    -0x1.0000000000000p+0, -0x1.34413509f79ffp-1, -0x1.34413509f79ffp-2,
    -0x1.ffbfc2bbc7802p-4, 0x0.0p+0, 0x1.bcb7b1526e50dp-54,
    0x1.68a288b60b7fcp-3, 0x1.34413509f79ffp-2, 0x1.e8927964fd5fdp-2,
    0x1.0000000000000p+0, 0x1.0000000000000p+1, 0x1.80071d1b9ba34p+1,
    0x1.05db618083a9ep+2, 0x1.8000000000000p+2, 0x1.4000000000000p+3,
    0x1.9000000000000p+6, 0x1.2c00000000000p+8,
};

static const double asin_input[] = {
    -0x1.0000000000000p+0, -0x1.fffffffffffffp-1, -0x1.ccccccccccccdp-1,
    -0x1.8000000000000p-1, -0x1.0000000000000p-1, -0x1.0000000000000p-2,
    -0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.ccccccccccccdp-1, 0x1.fffffffffffffp-1,
    0x1.0000000000000p+0,
};
static const double asin_expected[] = {
    -0x1.921fb54442d18p+0, -0x1.921fb50442d18p+0, -0x1.1ea93705fa172p+0,
    -0x1.b235315c680dcp-1, -0x1.0c152382d7366p-1, -0x1.02be9ce0b87cdp-2,
    -0x0.0p+0, 0x0.0p+0, 0x1.02be9ce0b87cdp-2, 0x1.0c152382d7366p-1,
    0x1.b235315c680dcp-1, 0x1.1ea93705fa172p+0, 0x1.921fb50442d18p+0,
    0x1.921fb54442d18p+0,
};

static const double acos_input[] = {
    -0x1.0000000000000p+0, -0x1.fffffffffffffp-1, -0x1.ccccccccccccdp-1,
    -0x1.8000000000000p-1, -0x1.0000000000000p-1, -0x1.0000000000000p-2,
    -0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.ccccccccccccdp-1, 0x1.fffffffffffffp-1,
    0x1.0000000000000p+0,
};
static const double acos_expected[] = {
    0x1.921fb54442d18p+1, 0x1.921fb52442d18p+1, 0x1.586476251e745p+1,
    0x1.359d26f93b6c3p+1, 0x1.0c152382d7366p+1, 0x1.d2cf5c7c70f0cp+0,
    0x1.921fb54442d18p+0, 0x1.921fb54442d18p+0, 0x1.51700e0c14b25p+0,
    0x1.0c152382d7366p+0, 0x1.720a392c1d955p-1, 0x1.cdd9f8f922e98p-2,
    0x1.0000000000000p-26, 0x0.0p+0,
};

static const double lgamma_input[] = {
    -0x1.5000000000000p+3, -0x1.a000000000000p+2, -0x1.d99999999999ap+1,
    -0x1.4000000000000p+1, -0x1.8000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.5400000000000p+7,
    0x1.86a0000000000p+16,
};
static const double lgamma_expected[] = {
    -0x1.e4b670d05976ap+3, -0x1.98efc4eaa370dp+2, -0x1.6136a268d07a4p+0,
    -0x1.ccbf9f5ed0f60p-5, 0x1.b858151820f88p-1, 0x1.93616060ea5e2p+0,
    0x1.43f89a3f0edd4p+0, 0x1.96ee685defb2ep+0, 0x1.2f3a1ffcc7843p+1,
    0x1.26bb1bbce1fa4p+4, 0x1.26bb1bb9c8a88p+4, 0x1.2058e35f3deedp+1,
    0x1.49bbd81c16efap+0, 0x1.250d048e7a1c0p-1, 0x1.a051c372609e0p-3,
    0x0.0p+0, -0x1.eeb95b094c1a0p-4, 0x0.0p+0, 0x1.2383e809a67f0p-2,
    0x1.62e42fefa39ecp-1, 0x1.6d9625e359b88p+0, 0x1.99a8921a7f7cep+3,
    0x1.67225b4879462p+8, 0x1.5eb7f842af200p+9, 0x1.00a97b57f4c2dp+20,
};

static const double tgamma_input[] = {
    -0x1.5000000000000p+3, -0x1.a000000000000p+2, -0x1.d99999999999ap+1,
    -0x1.4000000000000p+1, -0x1.8000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.5400000000000p+7,
    0x1.86a0000000000p+16,
};
static const double tgamma_expected[] = {
    -0x1.1b7b1db2e47f3p-22, -0x1.b81b0e66884ffp-10, 0x1.01aef6b28aeb5p-2,
    -0x1.e3ff812e32181p-1, 0x1.2e7fb0bcdf4f1p+1, -0x1.3562a82ff49f1p+2,
    -0x1.c5bf891b4ef6bp+1, -0x1.39b4e8b50f62bp+2, -0x1.55f61032f6357p+3,
    -0x1.7d784024f119fp+26, 0x1.7d783fdb0ee61p+26, 0x1.306ea7b280d88p+3,
    0x1.d013fc47eeeebp+1, 0x1.c5bf891b4ef6ap+0, 0x1.39b4e8b50f62dp+0,
    0x1.0000000000000p+0, 0x1.c5bf891b4ef6bp-1, 0x1.0000000000000p+0,
    0x1.544fa6d47b391p+0, 0x1.0000000000000p+1, 0x1.0aebf5759a453p+2,
    0x1.6260000000000p+18, 0x1.166c698cf183bp+518, 0x1.f2054eb4d96ecp+1011,
    INFINITY,
};

static const double exp2_input[] = {
    -0x1.0cc0000000000p+10, -0x1.0c80000000000p+10, -0x1.ff00000000000p+9,
    -0x1.f400000000000p+9, -0x1.9000000000000p+6, -0x1.4000000000000p+3,
    -0x1.0000000000000p+0, -0x1.0000000000000p-1, -0x0.0p+0, 0x0.0p+0,
    0x1.0000000000000p-1, 0x1.0000000000000p+0, 0x1.4000000000000p+3,
    0x1.9000000000000p+6, 0x1.f400000000000p+9, 0x1.ff80000000000p+9,
    0x1.0000000000000p+10,
};
static const double exp2_expected[] = {
    0x0.0p+0, 0x0.0000000000001p-1022, 0x1.0000000000000p-1022,
    0x1.0000000000000p-1000, 0x1.0000000000000p-100, 0x1.0000000000000p-10,
    0x1.0000000000000p-1, 0x1.6a09e667f3bcdp-1, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.6a09e667f3bcdp+0, 0x1.0000000000000p+1,
    0x1.0000000000000p+10, 0x1.0000000000000p+100, 0x1.0000000000000p+1000,
    0x1.0000000000000p+1023, INFINITY,
};

static const double atan2_x[] = {
    0x0.0p+0, -0x0.0p+0, 0x0.0p+0, -0x0.0p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.8000000000000p+1, -0x1.8000000000000p+1, 0x1.7e43c8800759cp+996,
    0x1.56e1fc2f8f359p-997, INFINITY, -INFINITY, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, INFINITY, -INFINITY, INFINITY, -INFINITY,
    0x1.d99999999999ap+1, -0x1.81cd6c8b43958p+13,
};
static const double atan2_y[] = {
    0x0.0p+0, 0x0.0p+0, -0x0.0p+0, -0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.0000000000000p+2, 0x1.0000000000000p+2, 0x1.56e1fc2f8f359p-997,
    0x1.7e43c8800759cp+996, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    INFINITY, -INFINITY, INFINITY, INFINITY, -INFINITY, -INFINITY,
    -0x1.4000000000000p+1, 0x1.0624dd2f1a9fcp-10,
};
static const double atan2_expected[] = {
    0x0.0p+0, -0x0.0p+0, 0x1.921fb54442d18p+1, -0x1.921fb54442d18p+1,
    0x1.921fb54442d18p+0, -0x1.921fb54442d18p+0, 0x0.0p+0,
    0x1.921fb54442d18p+1, 0x1.921fb54442d18p-1, -0x1.921fb54442d18p-1,
    0x1.2d97c7f3321d2p+1, -0x1.2d97c7f3321d2p+1, 0x1.4978fa3269ee1p-1,
    -0x1.4978fa3269ee1p-1, 0x1.921fb54442d18p+0, 0x0.0p+0,
    0x1.921fb54442d18p+0, -0x1.921fb54442d18p+0, 0x0.0p+0,
    0x1.921fb54442d18p+1, 0x1.921fb54442d18p-1, -0x1.921fb54442d18p-1,
    0x1.2d97c7f3321d2p+1, -0x1.2d97c7f3321d2p+1, 0x1.151f0c76759eap+1,
    -0x1.921fb3e85e5e9p+0,
};

static const double fmod_x[] = {
    0x1.4000000000000p+3, -0x1.4000000000000p+3, 0x1.4000000000000p+3,
    -0x1.4000000000000p+3, 0x1.6000000000000p+2, -0x1.6000000000000p+2,
    0x1.0000000000000p-1, 0x1.8000000000000p+1, 0x1.0000000000000p+1,
    0x1.7e43c8800759cp+996, 0x1.7e43c8800759cp+996, 0x1.0000000000000p+52,
    0x1.56e1fc2f8f359p-997, 0x1.81cd6c8b43958p+13, -0x0.0p+0, 0x0.0p+0,
    0x1.4000000000000p+2, -0x1.4000000000000p+2, 0x1.4000000000000p+2,
    0x0.0p+0, INFINITY,
};
static const double fmod_y[] = {
    0x1.8000000000000p+1, 0x1.8000000000000p+1, -0x1.8000000000000p+1,
    -0x1.8000000000000p+1, 0x1.0000000000000p+1, 0x1.0000000000000p+1,
    0x1.0000000000000p-2, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.8000000000000p+1, 0x1.d333333333333p+2, 0x1.8000000000000p+1,
    0x1.b7cdfd9d7bdbbp-34, 0x1.8000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, INFINITY, -INFINITY, 0x0.0p+0, 0x0.0p+0,
    0x1.4000000000000p+2,
};
static const double fmod_expected[] = {
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x1.8000000000000p+0, -0x1.8000000000000p+0,
    0x0.0p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+1, 0x0.0p+0,
    0x1.75be2ae1f97e0p-1, 0x1.0000000000000p+0, 0x1.56e1fc2f8f359p-997,
    0x1.5b22d0e560000p-1, -0x0.0p+0, 0x0.0p+0, 0x1.4000000000000p+2,
    -0x1.4000000000000p+2, NAN, NAN, NAN,
};

static const double remainder_x[] = {
    0x1.4000000000000p+2, -0x1.4000000000000p+2, 0x1.4000000000000p+2,
    -0x1.4000000000000p+2, 0x1.0000000000000p+2, 0x1.8000000000000p+1,
    0x1.0000000000000p+1, 0x1.7e43c8800759cp+996, 0x1.0000000000000p+52,
    0x1.56e1fc2f8f359p-997, -0x0.0p+0, 0x0.0p+0, 0x1.4000000000000p+2,
    0x1.4000000000000p+2, INFINITY,
};
static const double remainder_y[] = {
    0x1.8000000000000p+1, 0x1.8000000000000p+1, -0x1.8000000000000p+1,
    -0x1.8000000000000p+1, 0x1.0000000000000p+1, 0x1.0000000000000p+1,
    0x1.8000000000000p+1, 0x1.8000000000000p+1, 0x1.8000000000000p+1,
    0x1.b7cdfd9d7bdbbp-34, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    INFINITY, 0x0.0p+0, 0x1.4000000000000p+2,
};
static const double remainder_expected[] = {
    -0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x0.0p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x0.0p+0, 0x1.0000000000000p+0,
    0x1.56e1fc2f8f359p-997, -0x0.0p+0, 0x0.0p+0, 0x1.4000000000000p+2, NAN,
    NAN,
};

static const double hypot_x[] = {
    0x1.8000000000000p+1, -0x1.8000000000000p+1, 0x1.4000000000000p+2,
    0x1.7e43c8800759cp+996, 0x1.56e1fc2f8f359p-997, 0x1.1ccf385ebc8a0p+1023,
    0x1.1ccf385ebc8a0p+1023, 0x0.0p+0, INFINITY, 0x1.0000000000000p+0,
    INFINITY, NAN,
};
static const double hypot_y[] = {
    0x1.0000000000000p+2, 0x1.0000000000000p+2, 0x1.8000000000000p+3,
    0x1.7e43c8800759cp+996, 0x1.56e1fc2f8f359p-997, 0x1.1ccf385ebc8a0p+1023,
    0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p+0, INFINITY, INFINITY, INFINITY,
};
static const double hypot_expected[] = {
    0x1.4000000000000p+2, 0x1.4000000000000p+2, 0x1.a000000000000p+3,
    0x1.0e4d50f99b211p+997, 0x1.e4e8d12762225p-997, 0x1.92c80954c51f5p+1023,
    0x1.1ccf385ebc8a0p+1023, 0x0.0p+0, INFINITY, INFINITY, INFINITY,
    INFINITY,
};

static const double fdim_x[] = {
    0x1.8000000000000p+1, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x1.1ccf385ebc8a0p+1023, INFINITY, INFINITY,
    0x0.0p+0,
};
static const double fdim_y[] = {
    0x1.0000000000000p+0, 0x1.8000000000000p+1, 0x1.0000000000000p+0,
    -0x1.8000000000000p+1, -0x1.1ccf385ebc8a0p+1023, INFINITY,
    0x1.0000000000000p+0, -0x0.0p+0,
};
static const double fdim_expected[] = {
    0x1.0000000000000p+1, 0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p+1, INFINITY,
    0x0.0p+0, INFINITY, 0x0.0p+0,
};

static const double copysign_x[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x0.0p+0, -0x0.0p+0, INFINITY,
    0x1.0000000000000p+0,
};
static const double copysign_y[] = {
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x0.0p+0,
};
static const double copysign_expected[] = {
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, -0x0.0p+0, 0x0.0p+0, -INFINITY,
    -0x1.0000000000000p+0,
};

static const double fmin_x[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+1, -0x0.0p+0, 0x0.0p+0, NAN,
    0x1.0000000000000p+0, -0x1.0000000000000p+0, INFINITY,
};
static const double fmin_y[] = {
    0x1.0000000000000p+1, 0x1.0000000000000p+0, 0x0.0p+0, -0x0.0p+0,
    0x1.0000000000000p+0, NAN, -0x1.0000000000000p+1, -INFINITY,
};
static const double fmin_expected[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x0.0p+0, -0x0.0p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+1,
    -INFINITY,
};

static const double fmax_x[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+1, -0x0.0p+0, 0x0.0p+0, NAN,
    0x1.0000000000000p+0, -0x1.0000000000000p+0, INFINITY,
};
static const double fmax_y[] = {
    0x1.0000000000000p+1, 0x1.0000000000000p+0, 0x0.0p+0, -0x0.0p+0,
    0x1.0000000000000p+0, NAN, -0x1.0000000000000p+1, -INFINITY,
};
static const double fmax_expected[] = {
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x0.0p+0, 0x0.0p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    INFINITY,
};

static const double nextafter_x[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x0.0p+0, -0x0.0p+0,
    0x0.0p+0, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x0.0000000000001p-1022, 0x1.1ccf385ebc8a0p+1023,
    -0x1.1ccf385ebc8a0p+1023,
};
static const double nextafter_y[] = {
    0x1.0000000000000p+1, 0x0.0p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x0.0p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, INFINITY, -INFINITY,
};
static const double nextafter_expected[] = {
    0x1.0000000000001p+0, 0x1.fffffffffffffp-1, 0x0.0000000000001p-1022,
    0x0.0000000000001p-1022, -0x0.0000000000001p-1022, -0x1.fffffffffffffp-1,
    0x1.0000000000000p+0, 0x0.0000000000002p-1022, 0x1.1ccf385ebc8a1p+1023,
    -0x1.1ccf385ebc8a1p+1023,
};

static const double ldexp_x[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.c000000000000p+1, 0x1.7e43c8800759cp+996, 0x0.0000000000001p-1022,
    0x0.0000000000001p-1022, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.81cd6c8b43958p+13,
};
static const double ldexp_y[] = {
    0x0.0p+0, 0x1.0000000000000p+0, -0x1.0000000000000p+0,
    0x1.4000000000000p+3, 0x1.4000000000000p+3, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x1.ff80000000000p+9, 0x1.0000000000000p+10,
    -0x1.0c80000000000p+10, -0x1.0cc0000000000p+10, -0x1.4000000000000p+4,
};
static const double ldexp_expected[] = {
    0x1.0000000000000p+0, 0x1.0000000000000p+1, 0x1.0000000000000p-1,
    0x1.c000000000000p+11, 0x1.7e43c8800759cp+1006, 0x0.0000000000002p-1022,
    0x0.0p+0, 0x1.0000000000000p+1023, INFINITY, 0x0.0000000000001p-1022,
    0x0.0p+0, 0x1.81cd6c8b43958p-7,
};

static const double scalbn_x[] = {
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x0.0p+0,
};
static const double scalbn_y[] = {
    0x1.8000000000000p+1, -0x1.8000000000000p+1, 0x1.ff80000000000p+10,
    -0x1.f400000000000p+9, 0x1.9000000000000p+6,
};
static const double scalbn_expected[] = {
    0x1.0000000000000p+4, 0x1.0000000000000p-2, INFINITY,
    -0x1.0000000000000p-1000, 0x0.0p+0,
};

static const double fma_a[] = {
    0x1.0000000000000p+1, 0x1.8000000000000p+0, 0x1.4e718d7d7625ap+664,
    0x1.0000000000000p+0, 0x1.999999999999ap-4, -0x1.0000000000000p+1,
    0x1.56e1fc2f8f359p-997, 0x1.8000000000000p+1,
};
static const double fma_b[] = {
    0x1.8000000000000p+1, 0x1.4000000000000p+1, 0x1.4e718d7d7625ap+664,
    0x1.0000000000000p+0, 0x1.4000000000000p+3, 0x1.8000000000000p+1,
    0x1.56e1fc2f8f359p-997, 0x1.0000000000000p+2,
};
static const double fma_c[] = {
    0x1.0000000000000p+2, -0x1.8000000000000p+1, 0x0.0p+0,
    0x0.0000000000001p-1022, -0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x0.0p+0, 0x1.8000000000000p+3,
};
static const double fma_expected[] = {
    0x1.4000000000000p+3, 0x1.8000000000000p-1, INFINITY,
    0x1.0000000000000p+0, 0x1.0000000000000p-54, -0x1.4000000000000p+2,
    0x0.0p+0, 0x1.8000000000000p+4,
};

static const double frexp_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double frexp_mantissa[] = {
    -0x1.7e43c8800759cp-1, -0x1.249ad2594c37dp-1, -0x1.2a05f20000000p-1,
    -0x1.81cd6c8b43958p-1, -0x1.e848000000000p-1, -0x1.f440000000000p-1,
    -0x1.9000000000000p-1, -0x1.4000000000000p-1, -0x1.d99999999999ap-1,
    -0x1.8000000000000p-1, -0x1.4000000000000p-1, -0x1.0000000000000p-1,
    -0x1.8000000000000p-1, -0x1.0000000000000p-1, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-1, -0x1.999999999999ap-1,
    -0x1.5798ee2308c3ap-1, -0x1.56e1fc2f8f359p-1, -0x1.0000000000000p-1,
    -0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p-1, 0x1.56e1fc2f8f359p-1,
    0x1.5798ee2308c3ap-1, 0x1.999999999999ap-1, 0x1.0000000000000p-1,
    0x1.0000000000000p-1, 0x1.8000000000000p-1, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x1.0000000000000p-1, 0x1.4000000000000p-1,
    0x1.8000000000000p-1, 0x1.d99999999999ap-1, 0x1.4000000000000p-1,
    0x1.9000000000000p-1, 0x1.f440000000000p-1, 0x1.81cd6c8b43958p-1,
    0x1.e848000000000p-1, 0x1.2a05f20000000p-1, 0x1.249ad2594c37dp-1,
    0x1.7e43c8800759cp-1,
};
static const int frexp_exponent[] = {
    997, 333, 34, 14, 20, 10, 7, 4, 2, 2, 2, 2, 1, 1, 0, 0, -1, -3, -26,
    -996, -1073, 0, 0, -1073, -996, -26, -3, -1, 0, 0, 1, 1, 2, 2, 2, 2, 4,
    7, 10, 14, 20, 34, 333, 997,
};

static const double modf_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double modf_integral[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81c8000000000p+13, -0x1.e848000000000p+19, -0x1.f400000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.8000000000000p+1,
    -0x1.8000000000000p+1, -0x1.0000000000000p+1, -0x1.0000000000000p+1,
    -0x1.0000000000000p+0, -0x1.0000000000000p+0, -0x0.0p+0, -0x0.0p+0,
    -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, -0x0.0p+0,
    0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x0.0p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+1, 0x1.0000000000000p+1, 0x1.8000000000000p+1,
    0x1.8000000000000p+1, 0x1.4000000000000p+3, 0x1.9000000000000p+6,
    0x1.f400000000000p+9, 0x1.81c8000000000p+13, 0x1.e848000000000p+19,
    0x1.2a05f20000000p+33, 0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const double modf_fraction[] = {
    -0x0.0p+0, -0x0.0p+0, -0x0.0p+0, -0x1.5b22d0e560000p-1, -0x0.0p+0,
    -0x1.0000000000000p-1, -0x0.0p+0, -0x0.0p+0, -0x1.6666666666668p-1,
    -0x0.0p+0, -0x1.0000000000000p-1, -0x0.0p+0, -0x1.0000000000000p-1,
    -0x0.0p+0, -0x1.8000000000000p-1, -0x1.0000000000000p-1,
    -0x1.0000000000000p-2, -0x1.999999999999ap-4, -0x1.5798ee2308c3ap-27,
    -0x1.56e1fc2f8f359p-997, -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0,
    0x0.0000000000001p-1022, 0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27,
    0x1.999999999999ap-4, 0x1.0000000000000p-2, 0x1.0000000000000p-1,
    0x1.8000000000000p-1, 0x0.0p+0, 0x1.0000000000000p-1, 0x0.0p+0,
    0x1.0000000000000p-1, 0x0.0p+0, 0x1.6666666666668p-1, 0x0.0p+0, 0x0.0p+0,
    0x1.0000000000000p-1, 0x1.5b22d0e560000p-1, 0x0.0p+0, 0x0.0p+0, 0x0.0p+0,
    0x0.0p+0,
};

static const double ilogb_input[] = {
    -0x1.7e43c8800759cp+996, -0x1.249ad2594c37dp+332, -0x1.2a05f20000000p+33,
    -0x1.81cd6c8b43958p+13, -0x1.e848000000000p+19, -0x1.f440000000000p+9,
    -0x1.9000000000000p+6, -0x1.4000000000000p+3, -0x1.d99999999999ap+1,
    -0x1.8000000000000p+1, -0x1.4000000000000p+1, -0x1.0000000000000p+1,
    -0x1.8000000000000p+0, -0x1.0000000000000p+0, -0x1.8000000000000p-1,
    -0x1.0000000000000p-1, -0x1.0000000000000p-2, -0x1.999999999999ap-4,
    -0x1.5798ee2308c3ap-27, -0x1.56e1fc2f8f359p-997,
    -0x0.0000000000001p-1022, -0x0.0p+0, 0x0.0p+0, 0x0.0000000000001p-1022,
    0x1.56e1fc2f8f359p-997, 0x1.5798ee2308c3ap-27, 0x1.999999999999ap-4,
    0x1.0000000000000p-2, 0x1.0000000000000p-1, 0x1.8000000000000p-1,
    0x1.0000000000000p+0, 0x1.8000000000000p+0, 0x1.0000000000000p+1,
    0x1.4000000000000p+1, 0x1.8000000000000p+1, 0x1.d99999999999ap+1,
    0x1.4000000000000p+3, 0x1.9000000000000p+6, 0x1.f440000000000p+9,
    0x1.81cd6c8b43958p+13, 0x1.e848000000000p+19, 0x1.2a05f20000000p+33,
    0x1.249ad2594c37dp+332, 0x1.7e43c8800759cp+996,
};
static const int ilogb_expected[] = {
    996, 332, 33, 13, 19, 9, 6, 3, 1, 1, 1, 1, 0, 0, -1, -1, -2, -4, -27,
    -997, -1074, -2147483648, -2147483648, -1074, -997, -27, -4, -2, -1, -1,
    0, 0, 1, 1, 1, 1, 3, 6, 9, 13, 19, 33, 332, 996,
};
static const double logb_expected[] = {
    0x1.f200000000000p+9, 0x1.4c00000000000p+8, 0x1.0800000000000p+5,
    0x1.a000000000000p+3, 0x1.3000000000000p+4, 0x1.2000000000000p+3,
    0x1.8000000000000p+2, 0x1.8000000000000p+1, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x0.0p+0, 0x0.0p+0, -0x1.0000000000000p+0, -0x1.0000000000000p+0,
    -0x1.0000000000000p+1, -0x1.0000000000000p+2, -0x1.b000000000000p+4,
    -0x1.f280000000000p+9, -0x1.0c80000000000p+10, -INFINITY, -INFINITY,
    -0x1.0c80000000000p+10, -0x1.f280000000000p+9, -0x1.b000000000000p+4,
    -0x1.0000000000000p+2, -0x1.0000000000000p+1, -0x1.0000000000000p+0,
    -0x1.0000000000000p+0, 0x0.0p+0, 0x0.0p+0, 0x1.0000000000000p+0,
    0x1.0000000000000p+0, 0x1.0000000000000p+0, 0x1.0000000000000p+0,
    0x1.8000000000000p+1, 0x1.8000000000000p+2, 0x1.2000000000000p+3,
    0x1.a000000000000p+3, 0x1.3000000000000p+4, 0x1.0800000000000p+5,
    0x1.4c00000000000p+8, 0x1.f200000000000p+9,
};

static const float acosf_input[] = {
    -0x1.0000000000000p+0f, -0x1.cccccc0000000p-1f, -0x1.8000000000000p-1f,
    -0x1.0000000000000p-1f, -0x1.0000000000000p-2f, -0x0.0p+0f,
    0x1.0000000000000p-2f, 0x1.0000000000000p-1f, 0x1.8000000000000p-1f,
    0x1.cccccc0000000p-1f, 0x1.0000000000000p+0f,
};
static const float acosf_expected[] = {
    0x1.921fb60000000p+1f, 0x1.5864760000000p+1f, 0x1.359d260000000p+1f,
    0x1.0c15240000000p+1f, 0x1.d2cf5c0000000p+0f, 0x1.921fb60000000p+0f,
    0x1.51700e0000000p+0f, 0x1.0c15240000000p+0f, 0x1.720a3a0000000p-1f,
    0x1.cdd9fc0000000p-2f, 0x0.0p+0f,
};

static const float asinf_input[] = {
    -0x1.0000000000000p+0f, -0x1.cccccc0000000p-1f, -0x1.8000000000000p-1f,
    -0x1.0000000000000p-1f, -0x1.0000000000000p-2f, -0x0.0p+0f,
    0x1.0000000000000p-2f, 0x1.0000000000000p-1f, 0x1.8000000000000p-1f,
    0x1.cccccc0000000p-1f, 0x1.0000000000000p+0f,
};
static const float asinf_expected[] = {
    -0x1.921fb60000000p+0f, -0x1.1ea9360000000p+0f, -0x1.b235320000000p-1f,
    -0x1.0c15240000000p-1f, -0x1.02be9c0000000p-2f, -0x0.0p+0f,
    0x1.02be9c0000000p-2f, 0x1.0c15240000000p-1f, 0x1.b235320000000p-1f,
    0x1.1ea9360000000p+0f, 0x1.921fb60000000p+0f,
};

static const float atanf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float atanf_expected[] = {
    -0x1.921fb60000000p+0f, -0x1.921fa40000000p+0f, -0x1.91de340000000p+0f,
    -0x1.8f905e0000000p+0f, -0x1.789bd20000000p+0f, -0x1.4e8c940000000p+0f,
    -0x1.30b6d80000000p+0f, -0x1.f730be0000000p-1f, -0x1.921fb60000000p-1f,
    -0x1.4978fa0000000p-1f, -0x1.dac6700000000p-2f, -0x1.f5b7600000000p-3f,
    -0x1.983e280000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.983e280000000p-4f, 0x1.f5b7600000000p-3f,
    0x1.dac6700000000p-2f, 0x1.4978fa0000000p-1f, 0x1.921fb60000000p-1f,
    0x1.f730be0000000p-1f, 0x1.30b6d80000000p+0f, 0x1.4e8c940000000p+0f,
    0x1.789bd20000000p+0f, 0x1.8f905e0000000p+0f, 0x1.91de340000000p+0f,
    0x1.921fa40000000p+0f,
};

static const float coshf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float coshf_expected[] = {
    INFINITY, INFINITY, INFINITY, INFINITY, 0x1.5829de0000000p+13f,
    0x1.43c6b80000000p+4f, 0x1.88776e0000000p+2f, 0x1.2d1bc20000000p+1f,
    0x1.8b07560000000p+0f, 0x1.4b705e0000000p+0f, 0x1.20ac180000000p+0f,
    0x1.080ab00000000p+0f, 0x1.0147f40000000p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0147f40000000p+0f,
    0x1.080ab00000000p+0f, 0x1.20ac180000000p+0f, 0x1.4b705e0000000p+0f,
    0x1.8b07560000000p+0f, 0x1.2d1bc20000000p+1f, 0x1.88776e0000000p+2f,
    0x1.43c6b80000000p+4f, 0x1.5829de0000000p+13f, INFINITY, INFINITY,
    INFINITY,
};

static const float sinhf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float sinhf_expected[] = {
    -INFINITY, -INFINITY, -INFINITY, -INFINITY, -0x1.5829dc0000000p+13f,
    -0x1.4361740000000p+4f, -0x1.83368c0000000p+2f, -0x1.108c3a0000000p+1f,
    -0x1.2cd9fc0000000p+0f, -0x1.a506b20000000p-1f, -0x1.0acd000000000p-1f,
    -0x1.02acce0000000p-2f, -0x1.9a48740000000p-4f, -0x1.5798ee0000000p-27f,
    -0x0.0p+0f, 0x1.5798ee0000000p-27f, 0x1.9a48740000000p-4f,
    0x1.02acce0000000p-2f, 0x1.0acd000000000p-1f, 0x1.a506b20000000p-1f,
    0x1.2cd9fc0000000p+0f, 0x1.108c3a0000000p+1f, 0x1.83368c0000000p+2f,
    0x1.4361740000000p+4f, 0x1.5829dc0000000p+13f, INFINITY, INFINITY,
    INFINITY,
};

static const float tanhf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float tanhf_expected[] = {
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x1.ff5fdc0000000p-1f,
    -0x1.f925820000000p-1f, -0x1.cf6f980000000p-1f, -0x1.85efac0000000p-1f,
    -0x1.45323e0000000p-1f, -0x1.d9353e0000000p-2f, -0x1.f597ea0000000p-3f,
    -0x1.983d780000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.983d780000000p-4f, 0x1.f597ea0000000p-3f,
    0x1.d9353e0000000p-2f, 0x1.45323e0000000p-1f, 0x1.85efac0000000p-1f,
    0x1.cf6f980000000p-1f, 0x1.f925820000000p-1f, 0x1.ff5fdc0000000p-1f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f,
};

static const float log10f_input[] = {
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float log10f_expected[] = {
    -0x1.0000000000000p+3f, -0x1.0000000000000p+0f, -0x1.3441360000000p-1f,
    -0x1.3441360000000p-2f, -0x1.ffbfc20000000p-4f, 0x0.0p+0f,
    0x1.68a2880000000p-3f, 0x1.977d960000000p-2f, 0x1.22eb560000000p-1f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+1f, 0x1.80071e0000000p+1f,
    0x1.8000000000000p+2f,
};

static const float log1pf_input[] = {
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float log1pf_expected[] = {
    -0x1.62e4300000000p+0f, -0x1.62e4300000000p-1f, -0x1.2696220000000p-2f,
    -0x1.af8e820000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.8663f80000000p-4f, 0x1.c8ff7c0000000p-3f,
    0x1.9f323e0000000p-2f, 0x1.1e85f60000000p-1f, 0x1.62e4300000000p-1f,
    0x1.d524100000000p-1f, 0x1.40b5120000000p+0f, 0x1.8c2d0e0000000p+0f,
    0x1.32ee3c0000000p+1f, 0x1.275e220000000p+2f, 0x1.ba31380000000p+2f,
    0x1.ba18ac0000000p+3f,
};

static const float log2f_input[] = {
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float log2f_expected[] = {
    -0x1.a934f00000000p+4f, -0x1.a934f00000000p+1f, -0x1.0000000000000p+1f,
    -0x1.0000000000000p+0f, -0x1.a8ff980000000p-2f, 0x0.0p+0f,
    0x1.2b80340000000p-1f, 0x1.5269e20000000p+0f, 0x1.e334dc0000000p+0f,
    0x1.a934f00000000p+1f, 0x1.a934f00000000p+2f, 0x1.3eed9c0000000p+3f,
    0x1.3ee7b40000000p+4f,
};

static const float exp2f_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float exp2f_expected[] = {
    0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x1.0000000000000p-100f,
    0x1.0000000000000p-10f, 0x1.3b2c480000000p-4f, 0x1.6a09e60000000p-3f,
    0x1.6a09e60000000p-2f, 0x1.0000000000000p-1f, 0x1.306fe00000000p-1f,
    0x1.6a09e60000000p-1f, 0x1.ae89fa0000000p-1f, 0x1.ddb6800000000p-1f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    0x1.125fbe0000000p+0f, 0x1.306fe00000000p+0f, 0x1.6a09e60000000p+0f,
    0x1.ae89fa0000000p+0f, 0x1.0000000000000p+1f, 0x1.6a09e60000000p+1f,
    0x1.6a09e60000000p+2f, 0x1.9fdf8c0000000p+3f, 0x1.0000000000000p+10f,
    0x1.0000000000000p+100f, INFINITY, INFINITY,
};

static const float roundf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float roundf_expected[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f480000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.0000000000000p+2f,
    -0x1.8000000000000p+1f, -0x1.0000000000000p+1f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x0.0p+0f, -0x0.0p+0f,
    -0x0.0p+0f, -0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+1f, 0x1.8000000000000p+1f, 0x1.0000000000000p+2f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f480000000000p+9f,
    0x1.e848000000000p+19f,
};

static const float truncf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float truncf_expected[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f400000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.8000000000000p+1f,
    -0x1.0000000000000p+1f, -0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
    -0x0.0p+0f, -0x0.0p+0f, -0x0.0p+0f, -0x0.0p+0f, -0x0.0p+0f, -0x0.0p+0f,
    0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+1f,
    0x1.8000000000000p+1f, 0x1.4000000000000p+3f, 0x1.9000000000000p+6f,
    0x1.f400000000000p+9f, 0x1.e848000000000p+19f,
};

static const float cbrtf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float cbrtf_expected[] = {
    -0x1.2a05f20000000p+33f, -0x1.9000000000000p+6f, -0x1.400da60000000p+3f,
    -0x1.290fca0000000p+2f, -0x1.13c4840000000p+1f, -0x1.8bf33e0000000p+0f,
    -0x1.5b720a0000000p+0f, -0x1.250bfe0000000p+0f, -0x1.0000000000000p+0f,
    -0x1.d12ed00000000p-1f, -0x1.965fea0000000p-1f, -0x1.428a300000000p-1f,
    -0x1.db4c780000000p-2f, -0x1.1a62d60000000p-9f, -0x0.0p+0f,
    0x1.1a62d60000000p-9f, 0x1.db4c780000000p-2f, 0x1.428a300000000p-1f,
    0x1.965fea0000000p-1f, 0x1.d12ed00000000p-1f, 0x1.0000000000000p+0f,
    0x1.250bfe0000000p+0f, 0x1.5b720a0000000p+0f, 0x1.8bf33e0000000p+0f,
    0x1.13c4840000000p+1f, 0x1.290fca0000000p+2f, 0x1.400da60000000p+3f,
    0x1.9000000000000p+6f,
};

static const float expm1f_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float expm1f_expected[] = {
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, -0x1.fffa0c0000000p-1f, -0x1.f357700000000p-1f,
    -0x1.d5f8f40000000p-1f, -0x1.8dc1e20000000p-1f, -0x1.43a54e0000000p-1f,
    -0x1.0e25f80000000p-1f, -0x1.92e9a00000000p-2f, -0x1.c504180000000p-3f,
    -0x1.85c9340000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.aec7b40000000p-4f, 0x1.22d7900000000p-2f,
    0x1.4c25320000000p-1f, 0x1.1df3b60000000p+0f, 0x1.b7e1520000000p+0f,
    0x1.bda7fc0000000p+1f, 0x1.65d6fe0000000p+3f, 0x1.3b94160000000p+5f,
    0x1.5825dc0000000p+14f, INFINITY, INFINITY, INFINITY,
};

static const float erff_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float erff_expected[] = {
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x1.fffffa0000000p-1f,
    -0x1.ffcaa80000000p-1f, -0x1.eea5560000000p-1f, -0x1.af767a0000000p-1f,
    -0x1.6c1c980000000p-1f, -0x1.0a7ef60000000p-1f, -0x1.1af54e0000000p-2f,
    -0x1.cca5ea0000000p-4f, -0x1.83b5480000000p-27f, -0x0.0p+0f,
    0x1.83b5480000000p-27f, 0x1.cca5ea0000000p-4f, 0x1.1af54e0000000p-2f,
    0x1.0a7ef60000000p-1f, 0x1.6c1c980000000p-1f, 0x1.af767a0000000p-1f,
    0x1.eea5560000000p-1f, 0x1.ffcaa80000000p-1f, 0x1.fffffa0000000p-1f,
    0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f,
};

static const float erfcf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float erfcf_expected[] = {
    0x1.0000000000000p+1f, 0x1.0000000000000p+1f, 0x1.0000000000000p+1f,
    0x1.0000000000000p+1f, 0x1.0000000000000p+1f, 0x1.fffffe0000000p+0f,
    0x1.ffe5540000000p+0f, 0x1.f752aa0000000p+0f, 0x1.d7bb3e0000000p+0f,
    0x1.b60e4c0000000p+0f, 0x1.853f7a0000000p+0f, 0x1.46bd540000000p+0f,
    0x1.1cca5e0000000p+0f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f, 0x1.c66b420000000p-1f, 0x1.7285580000000p-1f,
    0x1.eb02140000000p-2f, 0x1.27c6d20000000p-2f, 0x1.4226160000000p-3f,
    0x1.15aaa80000000p-5f, 0x1.aab85a0000000p-12f, 0x1.66f43c0000000p-23f,
    0x1.0000000000000p-149f, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f,
};

static const float lgammaf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, 0x1.5798ee0000000p-27f,
    0x1.99999a0000000p-4f, 0x1.0000000000000p-2f, 0x1.0000000000000p-1f,
    0x1.8000000000000p-1f, 0x1.0000000000000p+0f, 0x1.8000000000000p+0f,
    0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f, 0x1.4000000000000p+3f,
    0x1.9000000000000p+6f, 0x1.f440000000000p+9f, 0x1.e848000000000p+19f,
};
static const float lgammaf_expected[] = {
    INFINITY, INFINITY, -0x1.71a7000000000p+12f, INFINITY, INFINITY,
    -0x1.6136a20000000p+0f, -0x1.ccbfa00000000p-5f, 0x1.b858160000000p-1f,
    INFINITY, 0x1.9361600000000p+0f, 0x1.43f89a0000000p+0f,
    0x1.96ee680000000p+0f, 0x1.2f3a200000000p+1f, 0x1.26bb1c0000000p+4f,
    0x1.26bb1c0000000p+4f, 0x1.2058e40000000p+1f, 0x1.49bbd80000000p+0f,
    0x1.250d040000000p-1f, 0x1.a051c40000000p-3f, 0x0.0p+0f,
    -0x1.eeb95c0000000p-4f, 0x1.2383e80000000p-2f, 0x1.6d96260000000p+0f,
    0x1.99a8920000000p+3f, 0x1.67225c0000000p+8f, 0x1.714aca0000000p+12f,
    0x1.8719220000000p+23f,
};

static const float tgammaf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, 0x1.5798ee0000000p-27f,
    0x1.99999a0000000p-4f, 0x1.0000000000000p-2f, 0x1.0000000000000p-1f,
    0x1.8000000000000p-1f, 0x1.0000000000000p+0f, 0x1.8000000000000p+0f,
    0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f, 0x1.4000000000000p+3f,
    0x1.9000000000000p+6f, 0x1.f440000000000p+9f, 0x1.e848000000000p+19f,
};
static const float tgammaf_expected[] = {
    NAN, NAN, -0x0.0p+0f, NAN, NAN, 0x1.01aef80000000p-2f,
    -0x1.e3ff820000000p-1f, 0x1.2e7fb00000000p+1f, NAN,
    -0x1.3562a80000000p+2f, -0x1.c5bf8a0000000p+1f, -0x1.39b4e80000000p+2f,
    -0x1.55f6100000000p+3f, -0x1.7d78400000000p+26f, 0x1.7d78400000000p+26f,
    0x1.306ea80000000p+3f, 0x1.d013fc0000000p+1f, 0x1.c5bf8a0000000p+0f,
    0x1.39b4e80000000p+0f, 0x1.0000000000000p+0f, 0x1.c5bf8a0000000p-1f,
    0x1.544fa60000000p+0f, 0x1.0aebf60000000p+2f, 0x1.6260000000000p+18f,
    INFINITY, INFINITY, INFINITY,
};

static const float logbf_input[] = {
    -0x1.93e5940000000p+99f, -0x1.e848000000000p+19f, -0x1.f440000000000p+9f,
    -0x1.9000000000000p+6f, -0x1.4000000000000p+3f, -0x1.d9999a0000000p+1f,
    -0x1.4000000000000p+1f, -0x1.8000000000000p+0f, -0x1.0000000000000p+0f,
    -0x1.8000000000000p-1f, -0x1.0000000000000p-1f, -0x1.0000000000000p-2f,
    -0x1.99999a0000000p-4f, -0x1.5798ee0000000p-27f, -0x0.0p+0f,
    0x1.5798ee0000000p-27f, 0x1.99999a0000000p-4f, 0x1.0000000000000p-2f,
    0x1.0000000000000p-1f, 0x1.8000000000000p-1f, 0x1.0000000000000p+0f,
    0x1.8000000000000p+0f, 0x1.4000000000000p+1f, 0x1.d9999a0000000p+1f,
    0x1.4000000000000p+3f, 0x1.9000000000000p+6f, 0x1.f440000000000p+9f,
    0x1.e848000000000p+19f,
};
static const float logbf_expected[] = {
    0x1.8c00000000000p+6f, 0x1.3000000000000p+4f, 0x1.2000000000000p+3f,
    0x1.8000000000000p+2f, 0x1.8000000000000p+1f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f, 0x0.0p+0f, 0x0.0p+0f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p+1f, -0x1.0000000000000p+2f,
    -0x1.b000000000000p+4f, -INFINITY, -0x1.b000000000000p+4f,
    -0x1.0000000000000p+2f, -0x1.0000000000000p+1f, -0x1.0000000000000p+0f,
    -0x1.0000000000000p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x1.0000000000000p+0f,
    0x1.0000000000000p+0f, 0x1.8000000000000p+1f, 0x1.8000000000000p+2f,
    0x1.2000000000000p+3f, 0x1.3000000000000p+4f,
};

static const float atan2f_x[] = {
    0x0.0p+0f, -0x0.0p+0f, 0x0.0p+0f, -0x0.0p+0f, 0x1.0000000000000p+0f,
    0x0.0p+0f, 0x1.0000000000000p+0f, -0x1.0000000000000p+1f, INFINITY,
    0x1.0000000000000p+0f, INFINITY,
};
static const float atan2f_y[] = {
    0x0.0p+0f, 0x0.0p+0f, -0x0.0p+0f, -0x0.0p+0f, 0x0.0p+0f,
    -0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x1.8000000000000p+1f,
    0x1.0000000000000p+0f, INFINITY, INFINITY,
};
static const float atan2f_expected[] = {
    0x0.0p+0f, -0x0.0p+0f, 0x1.921fb60000000p+1f, -0x1.921fb60000000p+1f,
    0x1.921fb60000000p+0f, 0x1.921fb60000000p+1f, 0x1.921fb60000000p-1f,
    -0x1.2d0eae0000000p-1f, 0x1.921fb60000000p+0f, 0x0.0p+0f,
    0x1.921fb60000000p-1f,
};

static const float remainderf_x[] = {
    0x1.4000000000000p+2f, -0x1.4000000000000p+2f, 0x1.0000000000000p+2f,
    0x1.8000000000000p+1f, 0x1.4000000000000p+2f,
};
static const float remainderf_y[] = {
    0x1.8000000000000p+1f, 0x1.8000000000000p+1f, 0x1.0000000000000p+1f,
    0x1.0000000000000p+1f, INFINITY,
};
static const float remainderf_expected[] = {
    -0x1.0000000000000p+0f, 0x1.0000000000000p+0f, 0x0.0p+0f,
    -0x1.0000000000000p+0f, 0x1.4000000000000p+2f,
};

static const float hypotf_x[] = {
    0x1.8000000000000p+1f, 0x1.93e5940000000p+99f, 0x1.4484c00000000p-100f,
    INFINITY, 0x0.0p+0f,
};
static const float hypotf_y[] = {
    0x1.0000000000000p+2f, 0x1.93e5940000000p+99f, 0x1.4484c00000000p-100f,
    0x1.0000000000000p+0f, 0x0.0p+0f,
};
static const float hypotf_expected[] = {
    0x1.4000000000000p+2f, 0x1.1d99200000000p+100f, 0x1.caf0440000000p-100f,
    INFINITY, 0x0.0p+0f,
};

static const float fdimf_x[] = {
    0x1.8000000000000p+1f, 0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
};
static const float fdimf_y[] = {
    0x1.0000000000000p+0f, 0x1.8000000000000p+1f, -0x1.8000000000000p+1f,
};
static const float fdimf_expected[] = {
    0x1.0000000000000p+1f, 0x0.0p+0f, 0x1.0000000000000p+1f,
};

static const float copysignf_x[] = {
    0x1.0000000000000p+0f, -0x1.0000000000000p+0f, 0x0.0p+0f,
};
static const float copysignf_y[] = {
    -0x1.0000000000000p+0f, 0x1.0000000000000p+0f, -0x1.0000000000000p+0f,
};
static const float copysignf_expected[] = {
    -0x1.0000000000000p+0f, 0x1.0000000000000p+0f, -0x0.0p+0f,
};

static const float fminf_x[] = {
    0x1.0000000000000p+0f, -0x0.0p+0f, NAN,
};
static const float fminf_y[] = {
    0x1.0000000000000p+1f, 0x0.0p+0f, 0x1.0000000000000p+0f,
};
static const float fminf_expected[] = {
    0x1.0000000000000p+0f, -0x0.0p+0f, 0x1.0000000000000p+0f,
};

static const float fmaxf_x[] = {
    0x1.0000000000000p+0f, -0x0.0p+0f, NAN,
};
static const float fmaxf_y[] = {
    0x1.0000000000000p+1f, 0x0.0p+0f, 0x1.0000000000000p+0f,
};
static const float fmaxf_expected[] = {
    0x1.0000000000000p+1f, 0x0.0p+0f, 0x1.0000000000000p+0f,
};

static const float nextafterf_x[] = {
    0x1.0000000000000p+0f, 0x0.0p+0f, 0x1.0000000000000p+0f,
    0x1.ff933c0000000p+127f,
};
static const float nextafterf_y[] = {
    0x1.0000000000000p+1f, 0x1.0000000000000p+0f, 0x1.0000000000000p+0f,
    INFINITY,
};
static const float nextafterf_expected[] = {
    0x1.0000000000000p+0f, 0x0.0p+0f, 0x1.0000000000000p+0f,
    0x1.ff933c0000000p+127f,
};

static const float scalbnf_x[] = {
    0x1.0000000000000p+1f, 0x1.0000000000000p+1f, 0x0.0p+0f,
};
static const float scalbnf_y[] = {
    0x1.8000000000000p+1f, -0x1.8000000000000p+1f, 0x1.9000000000000p+6f,
};
static const float scalbnf_expected[] = {
    0x1.0000000000000p+4f, 0x1.0000000000000p-2f, 0x0.0p+0f,
};

static const float fmaf_a[] = {
    0x1.0000000000000p+1f, 0x1.8000000000000p+0f, 0x1.5af1d80000000p+66f,
    0x1.99999a0000000p-4f,
};
static const float fmaf_b[] = {
    0x1.8000000000000p+1f, 0x1.4000000000000p+1f, 0x1.5af1d80000000p+66f,
    0x1.4000000000000p+3f,
};
static const float fmaf_c[] = {
    0x1.0000000000000p+2f, -0x1.8000000000000p+1f, 0x0.0p+0f,
    -0x1.0000000000000p+0f,
};
static const float fmaf_expected[] = {
    0x1.4000000000000p+3f, 0x1.8000000000000p-1f, INFINITY,
    0x1.0000000000000p-54f,
};

static const float modff_input[] = {
    -0x1.93e5939a08ceap+99f, -0x1.81cd6c8b43958p+13f, -0x1.d99999999999ap+1f,
    -0x1.8000000000000p+0f, -0x1.0000000000000p+0f, -0x1.0000000000000p-1f,
    -0x0.0p+0f, 0x0.0p+0f, 0x1.0000000000000p-1f, 0x1.8000000000000p+0f,
    0x1.d99999999999ap+1f, 0x1.81cd6c8b43958p+13f, 0x1.93e5939a08ceap+99f,
    INFINITY, -INFINITY, NAN,
};
static const float modff_integral[] = {
    -0x1.93e5940000000p+99f, -0x1.81c8000000000p+13f, -0x1.8000000000000p+1f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p+0f, -0x0.0p+0f, -0x0.0p+0f,
    0x0.0p+0f, 0x0.0p+0f, 0x1.0000000000000p+0f, 0x1.8000000000000p+1f,
    0x1.81c8000000000p+13f, 0x1.93e5940000000p+99f, INFINITY, -INFINITY, NAN,
};
static const float modff_fraction[] = {
    -0x0.0p+0f, -0x1.5b00000000000p-1f, -0x1.6666680000000p-1f,
    -0x1.0000000000000p-1f, -0x0.0p+0f, -0x1.0000000000000p-1f, -0x0.0p+0f,
    0x0.0p+0f, 0x1.0000000000000p-1f, 0x1.0000000000000p-1f,
    0x1.6666680000000p-1f, 0x1.5b00000000000p-1f, 0x0.0p+0f, 0x0.0p+0f,
    -0x0.0p+0f, NAN,
};

static const float ilogbf_input[] = {
    -0x1.93e5939a08ceap+99f, -0x1.81cd6c8b43958p+13f, -0x1.d99999999999ap+1f,
    -0x1.0000000000000p+0f, -0x1.0000000000000p-1f, -0x0.0p+0f, 0x0.0p+0f,
    0x1.0000000000000p-1f, 0x1.8000000000000p+0f, 0x1.81cd6c8b43958p+13f,
    0x1.93e5939a08ceap+99f, 0x1.000000b3aeeabp-126f, 0x1.6d601ad376ab9p-150f,
    INFINITY, -INFINITY, NAN,
};
static const int ilogbf_expected[] = {
    99, 13, 1, 0, -1, -2147483648, -2147483648, -1, 0, 13, 99, -126, -149,
    2147483647, 2147483647, -2147483648,
};

static const long double ld_grid[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81cd6c8b43958p+13L,
    -0x1.d99999999999ap+1L, -0x1.4000000000000p+1L, -0x1.8000000000000p+0L,
    -0x1.0000000000000p+0L, -0x1.0000000000000p-1L, -0x0.0p+0L, 0x0.0p+0L,
    0x1.0000000000000p-1L, 0x1.0000000000000p+0L, 0x1.8000000000000p+0L,
    0x1.4000000000000p+1L, 0x1.d99999999999ap+1L, 0x1.81cd6c8b43958p+13L,
    0x1.7e43c8800759cp+996L, 0x1.999999999999ap-4L, 0x1.56e1fc2f8f359p-997L,
};

static const long double floorl_expected[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81d0000000000p+13L,
    -0x1.0000000000000p+2L, -0x1.8000000000000p+1L, -0x1.0000000000000p+1L,
    -0x1.0000000000000p+0L, -0x1.0000000000000p+0L, -0x0.0p+0L, 0x0.0p+0L,
    0x0.0p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+0L,
    0x1.0000000000000p+1L, 0x1.8000000000000p+1L, 0x1.81c8000000000p+13L,
    0x1.7e43c8800759cp+996L, 0x0.0p+0L, 0x0.0p+0L,
};

static const long double ceill_expected[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81c8000000000p+13L,
    -0x1.8000000000000p+1L, -0x1.0000000000000p+1L, -0x1.0000000000000p+0L,
    -0x1.0000000000000p+0L, -0x0.0p+0L, -0x0.0p+0L, 0x0.0p+0L,
    0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+1L,
    0x1.8000000000000p+1L, 0x1.0000000000000p+2L, 0x1.81d0000000000p+13L,
    0x1.7e43c8800759cp+996L, 0x1.0000000000000p+0L, 0x1.0000000000000p+0L,
};

static const long double truncl_expected[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81c8000000000p+13L,
    -0x1.8000000000000p+1L, -0x1.0000000000000p+1L, -0x1.0000000000000p+0L,
    -0x1.0000000000000p+0L, -0x0.0p+0L, -0x0.0p+0L, 0x0.0p+0L, 0x0.0p+0L,
    0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+1L,
    0x1.8000000000000p+1L, 0x1.81c8000000000p+13L, 0x1.7e43c8800759cp+996L,
    0x0.0p+0L, 0x0.0p+0L,
};

static const long double roundl_expected[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81d0000000000p+13L,
    -0x1.0000000000000p+2L, -0x1.8000000000000p+1L, -0x1.0000000000000p+1L,
    -0x1.0000000000000p+0L, -0x1.0000000000000p+0L, -0x0.0p+0L, 0x0.0p+0L,
    0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+1L,
    0x1.8000000000000p+1L, 0x1.0000000000000p+2L, 0x1.81d0000000000p+13L,
    0x1.7e43c8800759cp+996L, 0x0.0p+0L, 0x0.0p+0L,
};

static const long double sqrtl_expected[] = {
    NAN, NAN, NAN, NAN, NAN, NAN, NAN, -0x0.0p+0L, 0x0.0p+0L,
    0x1.6a09e667f3bcdp-1L, 0x1.0000000000000p+0L, 0x1.3988e1409212ep+0L,
    0x1.94c583ada5b53p+0L, 0x1.ec6d0353167a9p+0L, 0x1.bc71c5eab9ed8p+6L,
    0x1.38d352e5096afp+498L, 0x1.43d136248490fp-2L, 0x1.a2fe76a3f9475p-499L,
};

static const long double fabsl_expected[] = {
    0x1.7e43c8800759cp+996L, 0x1.81cd6c8b43958p+13L, 0x1.d99999999999ap+1L,
    0x1.4000000000000p+1L, 0x1.8000000000000p+0L, 0x1.0000000000000p+0L,
    0x1.0000000000000p-1L, 0x0.0p+0L, 0x0.0p+0L, 0x1.0000000000000p-1L,
    0x1.0000000000000p+0L, 0x1.8000000000000p+0L, 0x1.4000000000000p+1L,
    0x1.d99999999999ap+1L, 0x1.81cd6c8b43958p+13L, 0x1.7e43c8800759cp+996L,
    0x1.999999999999ap-4L, 0x1.56e1fc2f8f359p-997L,
};

static const long double fmodl_x[] = {
    -0x1.4000000000000p+3L, 0x1.4000000000000p+3L, 0x1.6000000000000p+2L,
    0x1.7e43c8800759cp+996L, -0x0.0p+0L, 0x1.81cd6c8b43958p+13L,
};
static const long double fmodl_y[] = {
    0x1.8000000000000p+1L, -0x1.8000000000000p+1L, 0x1.0000000000000p+1L,
    0x1.8000000000000p+1L, 0x1.0000000000000p+0L, 0x1.8000000000000p+0L,
};
static const long double fmodl_expected[] = {
    -0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.8000000000000p+0L,
    0x0.0p+0L, -0x0.0p+0L, 0x1.5b22d0e560000p-1L,
};

static const long double copysignl_x[] = {
    0x1.0000000000000p+0L, -0x1.0000000000000p+0L, 0x0.0p+0L,
};
static const long double copysignl_y[] = {
    -0x1.0000000000000p+0L, 0x1.0000000000000p+0L, -0x1.0000000000000p+0L,
};
static const long double copysignl_expected[] = {
    -0x1.0000000000000p+0L, 0x1.0000000000000p+0L, -0x0.0p+0L,
};

static const long double fminl_x[] = {
    0x1.0000000000000p+0L, -0x0.0p+0L, NAN,
};
static const long double fminl_y[] = {
    0x1.0000000000000p+1L, 0x0.0p+0L, 0x1.0000000000000p+0L,
};
static const long double fminl_expected[] = {
    0x1.0000000000000p+0L, -0x0.0p+0L, 0x1.0000000000000p+0L,
};

static const long double fmaxl_x[] = {
    0x1.0000000000000p+0L, -0x0.0p+0L, NAN,
};
static const long double fmaxl_y[] = {
    0x1.0000000000000p+1L, 0x0.0p+0L, 0x1.0000000000000p+0L,
};
static const long double fmaxl_expected[] = {
    0x1.0000000000000p+1L, 0x0.0p+0L, 0x1.0000000000000p+0L,
};

static const long double ldexpl_input[] = {
    0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+0L,
    0x1.0000000000000p+0L, 0x1.0000000000000p+0L, 0x1.0000000000000p+0L,
    0x1.0000000000000p+0L, 0x1.8000000000000p+0L, 0x1.8000000000000p+0L,
    0x1.8000000000000p+0L, 0x1.8000000000000p+0L, 0x1.8000000000000p+0L,
    0x1.8000000000000p+0L, 0x1.8000000000000p+0L, -0x1.0000000000000p+0L,
    -0x1.0000000000000p+0L, -0x1.0000000000000p+0L, -0x1.0000000000000p+0L,
    -0x1.0000000000000p+0L, -0x1.0000000000000p+0L, -0x1.0000000000000p+0L,
    0x0.0000000000001p-1022L, 0x0.0000000000001p-1022L,
    0x0.0000000000001p-1022L, 0x0.0000000000001p-1022L,
    0x0.0000000000001p-1022L, 0x0.0000000000001p-1022L,
    0x0.0000000000001p-1022L, 0x1.7e43c8800759cp+996L,
    0x1.7e43c8800759cp+996L, 0x1.7e43c8800759cp+996L,
    0x1.7e43c8800759cp+996L, 0x1.7e43c8800759cp+996L,
    0x1.7e43c8800759cp+996L, 0x1.7e43c8800759cp+996L,
};
static const int ldexpl_exponent[] = {
    0, 5, -5, 10, -10, 100, -100, 0, 5, -5, 10, -10, 100, -100, 0, 5, -5, 10,
    -10, 100, -100, 0, 5, -5, 10, -10, 100, -100, 0, 5, -5, 10, -10, 100,
    -100,
};
static const long double ldexpl_expected[] = {
    0x1.0000000000000p+0L, 0x1.0000000000000p+5L, 0x1.0000000000000p-5L,
    0x1.0000000000000p+10L, 0x1.0000000000000p-10L, 0x1.0000000000000p+100L,
    0x1.0000000000000p-100L, 0x1.8000000000000p+0L, 0x1.8000000000000p+5L,
    0x1.8000000000000p-5L, 0x1.8000000000000p+10L, 0x1.8000000000000p-10L,
    0x1.8000000000000p+100L, 0x1.8000000000000p-100L, -0x1.0000000000000p+0L,
    -0x1.0000000000000p+5L, -0x1.0000000000000p-5L, -0x1.0000000000000p+10L,
    -0x1.0000000000000p-10L, -0x1.0000000000000p+100L,
    -0x1.0000000000000p-100L, 0x0.0000000000001p-1022L,
    0x0.0000000000001p-1017L, 0x0.0000000000001p-1027L,
    0x0.0000000000001p-1012L, 0x0.0000000000001p-1032L,
    0x0.0000000000001p-922L, 0x0.0000000000001p-1122L,
    0x1.7e43c8800759cp+996L, 0x1.7e43c8800759cp+1001L,
    0x1.7e43c8800759cp+991L, 0x1.7e43c8800759cp+1006L,
    0x1.7e43c8800759cp+986L, 0x1.7e43c8800759cp+1096L,
    0x1.7e43c8800759cp+896L,
};

static const long double frexpl_input[] = {
    0x1.0000000000000p+0L, 0x1.8000000000000p+0L, -0x1.0000000000000p+0L,
    0x1.999999999999ap-4L, 0x1.56e1fc2f8f359p-997L, 0x1.7e43c8800759cp+996L,
    -0x1.81cd6c8b43958p+13L,
};
static const long double frexpl_mantissa[] = {
    0x1.0000000000000p-1L, 0x1.8000000000000p-1L, -0x1.0000000000000p-1L,
    0x1.999999999999ap-1L, 0x1.56e1fc2f8f359p-1L, 0x1.7e43c8800759cp-1L,
    -0x1.81cd6c8b43958p-1L,
};
static const int frexpl_exponent[] = {
    1, 1, 1, -3, -996, 997, 14,
};

static const long double modfl_input[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81cd6c8b43958p+13L,
    -0x1.d99999999999ap+1L, -0x1.8000000000000p+0L, -0x1.0000000000000p-1L,
    -0x0.0p+0L, 0x0.0p+0L, 0x1.0000000000000p-1L, 0x1.8000000000000p+0L,
    0x1.81cd6c8b43958p+13L, 0x1.7e43c8800759cp+996L,
};
static const long double modfl_integral[] = {
    -0x1.7e43c8800759cp+996L, -0x1.81c8000000000p+13L,
    -0x1.8000000000000p+1L, -0x1.0000000000000p+0L, -0x0.0p+0L, -0x0.0p+0L,
    0x0.0p+0L, 0x0.0p+0L, 0x1.0000000000000p+0L, 0x1.81c8000000000p+13L,
    0x1.7e43c8800759cp+996L,
};
static const long double modfl_fraction[] = {
    -0x0.0p+0L, -0x1.5b22d0e560000p-1L, -0x1.6666666666668p-1L,
    -0x1.0000000000000p-1L, -0x1.0000000000000p-1L, -0x0.0p+0L, 0x0.0p+0L,
    0x1.0000000000000p-1L, 0x1.0000000000000p-1L, 0x1.5b22d0e560000p-1L,
    0x0.0p+0L,
};

/* ---------------------------------------------------------------- */
/* Checks                                                           */
/* ---------------------------------------------------------------- */

static void test_unary_tables(void) {
    CHECK_TABLE(fabs, fabs, fabs_input, fabs_expected,
                1e-12);
    CHECK_TABLE(cbrt, cbrt, cbrt_input, cbrt_expected,
                1e-12);
    CHECK_TABLE(atan, atan, atan_input, atan_expected,
                1e-12);
    CHECK_TABLE(sinh, sinh, sinh_input, sinh_expected,
                1e-12);
    CHECK_TABLE(cosh, cosh, cosh_input, cosh_expected,
                1e-12);
    CHECK_TABLE(tanh, tanh, tanh_input, tanh_expected,
                1e-12);
    CHECK_TABLE(erf, erf, erf_input, erf_expected,
                1e-12);
    CHECK_TABLE(erfc, erfc, erfc_input, erfc_expected,
                1e-12);
    CHECK_TABLE(exp, exp, exp_input, exp_expected,
                1e-12);
    CHECK_TABLE(expm1, expm1, expm1_input, expm1_expected,
                1e-12);
    CHECK_TABLE(log1p, log1p, log1p_input, log1p_expected,
                1e-12);
    CHECK_TABLE_EXACT(floor, floor, floor_input,
                      floor_expected);
    CHECK_TABLE_EXACT(ceil, ceil, ceil_input,
                      ceil_expected);
    CHECK_TABLE_EXACT(trunc, trunc, trunc_input,
                      trunc_expected);
    CHECK_TABLE_EXACT(round, round, round_input,
                      round_expected);
    CHECK_TABLE(sin, sin, sin_input, sin_expected,
                1e-12);
    CHECK_TABLE(cos, cos, cos_input, cos_expected,
                1e-12);
    CHECK_TABLE(tan, tan, tan_input, tan_expected,
                1e-12);
    CHECK_TABLE_EXACT(sqrt, sqrt, sqrt_input,
                      sqrt_expected);
    CHECK_TABLE(log, log, log_input, log_expected,
                1e-12);
    CHECK_TABLE(log2, log2, log2_input, log2_expected,
                1e-12);
    CHECK_TABLE(log10, log10, log10_input, log10_expected,
                1e-12);
    CHECK_TABLE(asin, asin, asin_input, asin_expected,
                1e-12);
    CHECK_TABLE(acos, acos, acos_input, acos_expected,
                1e-12);
    CHECK_TABLE(lgamma, lgamma, lgamma_input, lgamma_expected,
                1e-12);
    CHECK_TABLE(tgamma, tgamma, tgamma_input, tgamma_expected,
                1e-12);
    CHECK_TABLE(exp2, exp2, exp2_input, exp2_expected,
                1e-12);
}

static void test_pair_tables(void) {
    CHECK_PAIRS(atan2, atan2, atan2_x, atan2_y,
                atan2_expected, 1e-12);
    CHECK_PAIRS_EXACT(fmod, fmod, fmod_x, fmod_y,
                      fmod_expected);
    CHECK_PAIRS_EXACT(remainder, remainder, remainder_x, remainder_y,
                      remainder_expected);
    CHECK_PAIRS(hypot, hypot, hypot_x, hypot_y,
                hypot_expected, 1e-12);
    CHECK_PAIRS(fdim, fdim, fdim_x, fdim_y,
                fdim_expected, 1e-12);
    CHECK_PAIRS(copysign, copysign, copysign_x, copysign_y,
                copysign_expected, 1e-12);
    CHECK_PAIRS(fmin, fmin, fmin_x, fmin_y,
                fmin_expected, 1e-12);
    CHECK_PAIRS(fmax, fmax, fmax_x, fmax_y,
                fmax_expected, 1e-12);
    CHECK_PAIRS(nextafter, nextafter, nextafter_x, nextafter_y,
                nextafter_expected, 1e-12);
    CHECK_PAIRS_EXACT(ldexp, ldexp, ldexp_x, ldexp_y,
                      ldexp_expected);
    CHECK_PAIRS_EXACT(scalbn, scalbn, scalbn_x, scalbn_y,
                      scalbn_expected);
}

static void test_fma_table(void) {
    size_t index;

    for (index = 0; index < sizeof fma_a / sizeof fma_a[0]; index++) {
        volatile double x = fma_a[index];
        volatile double y = fma_b[index];
        volatile double z = fma_c[index];

        if (!close_double("fma", index, fma(x, y, z),
                          fma_expected[index], 1e-12)) {
            failures++;
        }
    }
}

static void test_decomposition(void) {
    size_t index;

    for (index = 0; index < sizeof frexp_input / sizeof frexp_input[0];
         index++) {
        volatile double input = frexp_input[index];
        int exponent = 12345;
        double mantissa = frexp(input, &exponent);

        if (!exact_double("frexp.mantissa", index, mantissa,
                          frexp_mantissa[index])) {
            failures++;
        }
        if (exponent != frexp_exponent[index]) {
            printf("frexp[%zu]: exponent %d expected %d\n", index,
                   exponent, frexp_exponent[index]);
            failures++;
        }
    }

    for (index = 0; index < sizeof modf_input / sizeof modf_input[0];
         index++) {
        volatile double input = modf_input[index];
        double integral = 0.0;
        double fraction = modf(input, &integral);

        if (!exact_double("modf.fraction", index, fraction,
                          modf_fraction[index])) {
            failures++;
        }
        if (!exact_double("modf.integral", index, integral,
                          modf_integral[index])) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ilogb_input / sizeof ilogb_input[0];
         index++) {
        volatile double input = ilogb_input[index];

        if (ilogb(input) != ilogb_expected[index]) {
            printf("ilogb[%zu]: got %d expected %d\n", index,
                   ilogb(input), ilogb_expected[index]);
            failures++;
        }
        if (!exact_double("logb", index, logb(input),
                          logb_expected[index])) {
            failures++;
        }
    }
}

static void test_float_tables(void) {
    {
        size_t index;

        for (index = 0; index < sizeof acosf_input /
             sizeof acosf_input[0]; index++) {
            volatile float input = acosf_input[index];
            if (!close_float("acosf", index, acosf(input),
                              acosf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof asinf_input /
             sizeof asinf_input[0]; index++) {
            volatile float input = asinf_input[index];
            if (!close_float("asinf", index, asinf(input),
                              asinf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof atanf_input /
             sizeof atanf_input[0]; index++) {
            volatile float input = atanf_input[index];
            if (!close_float("atanf", index, atanf(input),
                              atanf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof coshf_input /
             sizeof coshf_input[0]; index++) {
            volatile float input = coshf_input[index];
            if (!close_float("coshf", index, coshf(input),
                              coshf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof sinhf_input /
             sizeof sinhf_input[0]; index++) {
            volatile float input = sinhf_input[index];
            if (!close_float("sinhf", index, sinhf(input),
                              sinhf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof tanhf_input /
             sizeof tanhf_input[0]; index++) {
            volatile float input = tanhf_input[index];
            if (!close_float("tanhf", index, tanhf(input),
                              tanhf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof log10f_input /
             sizeof log10f_input[0]; index++) {
            volatile float input = log10f_input[index];
            if (!close_float("log10f", index, log10f(input),
                              log10f_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof log1pf_input /
             sizeof log1pf_input[0]; index++) {
            volatile float input = log1pf_input[index];
            if (!close_float("log1pf", index, log1pf(input),
                              log1pf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof log2f_input /
             sizeof log2f_input[0]; index++) {
            volatile float input = log2f_input[index];
            if (!close_float("log2f", index, log2f(input),
                              log2f_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof exp2f_input /
             sizeof exp2f_input[0]; index++) {
            volatile float input = exp2f_input[index];
            if (!close_float("exp2f", index, exp2f(input),
                              exp2f_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof roundf_input /
             sizeof roundf_input[0]; index++) {
            volatile float input = roundf_input[index];
            if (!close_float("roundf", index, roundf(input),
                              roundf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof truncf_input /
             sizeof truncf_input[0]; index++) {
            volatile float input = truncf_input[index];
            if (!close_float("truncf", index, truncf(input),
                              truncf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof cbrtf_input /
             sizeof cbrtf_input[0]; index++) {
            volatile float input = cbrtf_input[index];
            if (!close_float("cbrtf", index, cbrtf(input),
                              cbrtf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof expm1f_input /
             sizeof expm1f_input[0]; index++) {
            volatile float input = expm1f_input[index];
            if (!close_float("expm1f", index, expm1f(input),
                              expm1f_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof erff_input /
             sizeof erff_input[0]; index++) {
            volatile float input = erff_input[index];
            if (!close_float("erff", index, erff(input),
                              erff_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof erfcf_input /
             sizeof erfcf_input[0]; index++) {
            volatile float input = erfcf_input[index];
            if (!close_float("erfcf", index, erfcf(input),
                              erfcf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof lgammaf_input /
             sizeof lgammaf_input[0]; index++) {
            volatile float input = lgammaf_input[index];
            if (!close_float("lgammaf", index, lgammaf(input),
                              lgammaf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof tgammaf_input /
             sizeof tgammaf_input[0]; index++) {
            volatile float input = tgammaf_input[index];
            if (!close_float("tgammaf", index, tgammaf(input),
                              tgammaf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof logbf_input /
             sizeof logbf_input[0]; index++) {
            volatile float input = logbf_input[index];
            if (!close_float("logbf", index, logbf(input),
                              logbf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof roundf_input / sizeof roundf_input[0];
             index++) {
            volatile float input = roundf_input[index];

            if (!exact_float("roundf", index, roundf(input),
                             roundf_expected[index])) {
                failures++;
            }
        }
        for (index = 0; index < sizeof truncf_input / sizeof truncf_input[0];
             index++) {
            volatile float input = truncf_input[index];

            if (!exact_float("truncf", index, truncf(input),
                             truncf_expected[index])) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof atan2f_x /
             sizeof atan2f_x[0]; index++) {
            volatile float left = atan2f_x[index];
            volatile float right = atan2f_y[index];
            if (!close_float("atan2f", index, atan2f(left, right),
                              atan2f_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof remainderf_x /
             sizeof remainderf_x[0]; index++) {
            volatile float left = remainderf_x[index];
            volatile float right = remainderf_y[index];
            if (!close_float("remainderf", index, remainderf(left, right),
                              remainderf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof hypotf_x /
             sizeof hypotf_x[0]; index++) {
            volatile float left = hypotf_x[index];
            volatile float right = hypotf_y[index];
            if (!close_float("hypotf", index, hypotf(left, right),
                              hypotf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof fdimf_x /
             sizeof fdimf_x[0]; index++) {
            volatile float left = fdimf_x[index];
            volatile float right = fdimf_y[index];
            if (!close_float("fdimf", index, fdimf(left, right),
                              fdimf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof copysignf_x /
             sizeof copysignf_x[0]; index++) {
            volatile float left = copysignf_x[index];
            volatile float right = copysignf_y[index];
            if (!close_float("copysignf", index, copysignf(left, right),
                              copysignf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof fminf_x /
             sizeof fminf_x[0]; index++) {
            volatile float left = fminf_x[index];
            volatile float right = fminf_y[index];
            if (!close_float("fminf", index, fminf(left, right),
                              fminf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof fmaxf_x /
             sizeof fmaxf_x[0]; index++) {
            volatile float left = fmaxf_x[index];
            volatile float right = fmaxf_y[index];
            if (!close_float("fmaxf", index, fmaxf(left, right),
                              fmaxf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof nextafterf_x /
             sizeof nextafterf_x[0]; index++) {
            volatile float left = nextafterf_x[index];
            volatile float right = nextafterf_y[index];
            if (!close_float("nextafterf", index, nextafterf(left, right),
                              nextafterf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof scalbnf_x /
             sizeof scalbnf_x[0]; index++) {
            volatile float left = scalbnf_x[index];
            volatile float right = scalbnf_y[index];
            if (!close_float("scalbnf", index, scalbnf(left, right),
                              scalbnf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof remainderf_x /
             sizeof remainderf_x[0]; index++) {
            volatile float left = remainderf_x[index];
            volatile float right = remainderf_y[index];

            if (!exact_float("remainderf", index,
                             remainderf(left, right),
                             remainderf_expected[index])) {
                failures++;
            }
        }
        for (index = 0; index < sizeof scalbnf_x / sizeof scalbnf_x[0];
             index++) {
            volatile float left = scalbnf_x[index];
            volatile int exponent = (int) scalbnf_y[index];

            if (!exact_float("scalbnf", index, scalbnf(left, exponent),
                             scalbnf_expected[index])) {
                failures++;
            }
        }
        for (index = 0; index < sizeof modff_input /
             sizeof modff_input[0]; index++) {
            volatile float input = modff_input[index];
            float integral = 0.0f;
            float fraction = modff(input, &integral);

            if (!exact_float("modff.fraction", index, fraction,
                             modff_fraction[index])) {
                failures++;
            }
            if (!exact_float("modff.integral", index, integral,
                             modff_integral[index])) {
                failures++;
            }
        }
        for (index = 0; index < sizeof ilogbf_input /
             sizeof ilogbf_input[0]; index++) {
            volatile float input = ilogbf_input[index];

            if (ilogbf(input) != ilogbf_expected[index]) {
                printf("ilogbf[%zu]: got %d expected %d\n", index,
                       ilogbf(input), ilogbf_expected[index]);
                failures++;
            }
        }
    }

    {
        size_t index;

        for (index = 0; index < sizeof fmaf_a /
             sizeof fmaf_a[0]; index++) {
            volatile float x = fmaf_a[index];
            volatile float y = fmaf_b[index];
            volatile float z = fmaf_c[index];
            if (!close_float("fmaf", index, fmaf(x, y, z),
                              fmaf_expected[index], 1e-5f)) {
                failures++;
            }
        }
    }

}

static void test_long_double_tables(void) {
    size_t index;

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("floorl", index, floorl(input),
                               floorl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("ceill", index, ceill(input),
                               ceill_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("truncl", index, truncl(input),
                               truncl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("roundl", index, roundl(input),
                               roundl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("sqrtl", index, sqrtl(input),
                               sqrtl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ld_grid / sizeof ld_grid[0];
         index++) {
        volatile long double input = ld_grid[index];
        if (!close_long_double("fabsl", index, fabsl(input),
                               fabsl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof fmodl_x / sizeof fmodl_x[0];
         index++) {
        volatile long double left = fmodl_x[index];
        volatile long double right = fmodl_y[index];
        if (!close_long_double("fmodl", index,
                               fmodl(left, right),
                               fmodl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof copysignl_x / sizeof copysignl_x[0];
         index++) {
        volatile long double left = copysignl_x[index];
        volatile long double right = copysignl_y[index];
        if (!close_long_double("copysignl", index,
                               copysignl(left, right),
                               copysignl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof fminl_x / sizeof fminl_x[0];
         index++) {
        volatile long double left = fminl_x[index];
        volatile long double right = fminl_y[index];
        if (!close_long_double("fminl", index,
                               fminl(left, right),
                               fminl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof fmaxl_x / sizeof fmaxl_x[0];
         index++) {
        volatile long double left = fmaxl_x[index];
        volatile long double right = fmaxl_y[index];
        if (!close_long_double("fmaxl", index,
                               fmaxl(left, right),
                               fmaxl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof ldexpl_input /
         sizeof ldexpl_input[0]; index++) {
        volatile long double input = ldexpl_input[index];
        if (!close_long_double("ldexpl", index,
                               ldexpl(input, ldexpl_exponent[index]),
                               ldexpl_expected[index], 1e-12L)) {
            failures++;
        }
    }

    for (index = 0; index < sizeof frexpl_input /
         sizeof frexpl_input[0]; index++) {
        volatile long double input = frexpl_input[index];
        int exponent = 12345;
        long double mantissa = frexpl(input, &exponent);

        if (!close_long_double("frexpl", index, mantissa,
                               frexpl_mantissa[index], 1e-12L) ||
            exponent != frexpl_exponent[index]) {
            if (exponent != frexpl_exponent[index]) {
                printf("frexpl[%zu]: exponent %d expected %d\n", index,
                       exponent, frexpl_exponent[index]);
            }
            failures++;
        }
    }

    for (index = 0; index < sizeof modfl_input /
         sizeof modfl_input[0]; index++) {
        volatile long double input = modfl_input[index];
        long double integral = 0.0L;
        long double fraction = modfl(input, &integral);

        if (!close_long_double("modfl.fraction", index, fraction,
                               modfl_fraction[index], 0.0L)) {
            failures++;
        }
        if (!close_long_double("modfl.integral", index, integral,
                               modfl_integral[index], 0.0L)) {
            failures++;
        }
    }
}

static void test_special_values(void) {
    volatile double inf = INFINITY;
    volatile double nan_value = NAN;
    volatile double zero = 0.0;
    volatile double negative_zero = -0.0;
    volatile float float_inf = INFINITY;
    volatile float float_nan = NAN;
    volatile float float_zero = 0.0f;
    volatile float float_negative_zero = -0.0f;

    expect_double("fabs(-0.0)", fabs(negative_zero), 0.0);
    expect_int("isnan(fabs(NAN))", isnan(fabs(nan_value)), 1);
    expect_double("floor(-0.0)", floor(negative_zero), -0.0);
    expect_double("floor(INFINITY)", floor(inf), INFINITY);
    expect_double("floor(-INFINITY)", floor(-inf), -INFINITY);
    expect_double("ceil(-0.0)", ceil(negative_zero), -0.0);
    expect_double("ceil(-0.5)", ceil(-0.5), -0.0);
    expect_double("trunc(-0.0)", trunc(negative_zero), -0.0);
    expect_double("round(-0.0)", round(negative_zero), -0.0);
    expect_double("round(0.5)", round(0.5), 1.0);
    expect_double("round(-0.5)", round(-0.5), -1.0);
    expect_double("round(2.5)", round(2.5), 3.0);
    expect_double("round(-2.5)", round(-2.5), -3.0);
    expect_double("sqrt(-0.0)", sqrt(negative_zero), -0.0);
    expect_int("isnan(sqrt(-1.0))", isnan(sqrt(-1.0)), 1);
    expect_double("sqrt(INFINITY)", sqrt(inf), INFINITY);
    expect_double("cbrt(-0.0)", cbrt(negative_zero), -0.0);
    expect_double("cbrt(-8.0)", cbrt(-8.0), -2.0);
    expect_double("fmod(-0.0, 1.0)", fmod(negative_zero, 1.0), -0.0);
    expect_double("fmod(0.0, -1.0)", fmod(zero, -1.0), 0.0);
    expect_double("fmod(5.0, INFINITY)", fmod(5.0, inf), 5.0);
    expect_int("isnan(fmod(5.0, 0.0))", isnan(fmod(5.0, zero)), 1);
    expect_int("isnan(fmod(INFINITY, 5.0))", isnan(fmod(inf, 5.0)), 1);
    expect_int("isnan(remainder(5.0, 0.0))", isnan(remainder(5.0, zero)), 1);
    expect_int("isnan(remainder(INFINITY, 5.0))", isnan(remainder(inf, 5.0)), 1);
    expect_double("fmin(-0.0, 0.0)", fmin(negative_zero, zero), -0.0);
    expect_double("fmin(0.0, -0.0)", fmin(zero, negative_zero), -0.0);
    expect_double("fmax(-0.0, 0.0)", fmax(negative_zero, zero), 0.0);
    expect_double("fmax(NAN, 1.0)", fmax(nan_value, 1.0), 1.0);
    expect_double("fmin(1.0, NAN)", fmin(1.0, nan_value), 1.0);
    expect_double("fdim(INFINITY, INFINITY)", fdim(inf, inf), 0.0);
    expect_double("fdim(INFINITY, 1.0)", fdim(inf, 1.0), INFINITY);
    expect_double("hypot(INFINITY, NAN)", hypot(inf, nan_value), INFINITY);
    expect_int("isnan(hypot(NAN, 1.0))", isnan(hypot(nan_value, 1.0)), 1);
    expect_double("nextafter(0.0, 1.0)", nextafter(zero, 1.0), 5e-324);
    expect_double("nextafter(-0.0, -1.0)", nextafter(negative_zero, -1.0), -5e-324);
    expect_double("nextafter(1.0, 1.0)", nextafter(1.0, 1.0), 1.0);
    expect_double("log(0.0)", log(zero), -INFINITY);
    expect_int("isnan(log(-1.0))", isnan(log(-1.0)), 1);
    expect_double("log(INFINITY)", log(inf), INFINITY);
    expect_double("log2(0.0)", log2(zero), -INFINITY);
    expect_double("exp(INFINITY)", exp(inf), INFINITY);
    expect_double("exp(-INFINITY)", exp(-inf), 0.0);
    expect_double("exp(0.0)", exp(zero), 1.0);
    expect_double("expm1(-0.0)", expm1(negative_zero), -0.0);
    expect_double("exp2(0.0)", exp2(zero), 1.0);
    expect_double("exp2(1024.0)", exp2(1024.0), INFINITY);
    expect_double("exp2(-1075.0)", exp2(-1075.0), 0.0);
    expect_double("log1p(-0.0)", log1p(negative_zero), -0.0);
    expect_double("log1p(-1.0)", log1p(-1.0), -INFINITY);
    expect_int("isnan(log1p(-2.0))", isnan(log1p(-2.0)), 1);
    expect_int("isnan(sin(INFINITY))", isnan(sin(inf)), 1);
    expect_double("sin(-0.0)", sin(negative_zero), -0.0);
    expect_double("cos(0.0)", cos(zero), 1.0);
    expect_int("isnan(cos(INFINITY))", isnan(cos(inf)), 1);
    expect_double("tan(-0.0)", tan(negative_zero), -0.0);
    expect_int("isnan(tan(INFINITY))", isnan(tan(inf)), 1);
    expect_double("asin(1.0)", asin(1.0), 0x1.921fb54442d18p+0);
    expect_double("asin(-1.0)", asin(-1.0), -0x1.921fb54442d18p+0);
    expect_int("isnan(asin(2.0))", isnan(asin(2.0)), 1);
    expect_double("acos(1.0)", acos(1.0), 0.0);
    expect_double("acos(-1.0)", acos(-1.0), 0x1.921fb54442d18p+1);
    expect_int("isnan(acos(2.0))", isnan(acos(2.0)), 1);
    expect_double("atan(INFINITY)", atan(inf), 0x1.921fb54442d18p+0);
    expect_double("atan(-INFINITY)", atan(-inf), -0x1.921fb54442d18p+0);
    expect_double("atan2(0.0, -0.0)", atan2(zero, negative_zero), 0x1.921fb54442d18p+1);
    expect_double("atan2(-0.0, -0.0)", atan2(negative_zero, negative_zero), -0x1.921fb54442d18p+1);
    expect_double("atan2(INFINITY, INFINITY)", atan2(inf, inf), 0x1.921fb54442d18p-1);
    expect_double("atan2(-INFINITY, INFINITY)", atan2(-inf, inf), -0x1.921fb54442d18p-1);
    expect_double("atan2(1.0, INFINITY)", atan2(1.0, inf), 0.0);
    expect_double("sinh(INFINITY)", sinh(inf), INFINITY);
    expect_double("sinh(-0.0)", sinh(negative_zero), -0.0);
    expect_double("cosh(-INFINITY)", cosh(-inf), INFINITY);
    expect_double("cosh(0.0)", cosh(zero), 1.0);
    expect_double("tanh(INFINITY)", tanh(inf), 1.0);
    expect_double("tanh(-INFINITY)", tanh(-inf), -1.0);
    expect_double("tanh(-0.0)", tanh(negative_zero), -0.0);
    expect_double("erf(INFINITY)", erf(inf), 1.0);
    expect_double("erf(-INFINITY)", erf(-inf), -1.0);
    expect_double("erfc(INFINITY)", erfc(inf), 0.0);
    expect_double("erfc(-INFINITY)", erfc(-inf), 2.0);
    expect_double("lgamma(0.0)", lgamma(zero), INFINITY);
    expect_double("lgamma(-1.0)", lgamma(-1.0), INFINITY);
    expect_double("lgamma(INFINITY)", lgamma(inf), INFINITY);
    expect_double("tgamma(0.0)", tgamma(zero), INFINITY);
    expect_double("tgamma(-0.0)", tgamma(negative_zero), -INFINITY);
    expect_int("isnan(tgamma(-1.0))", isnan(tgamma(-1.0)), 1);
    expect_double("tgamma(INFINITY)", tgamma(inf), INFINITY);
    expect_int("isnan(tgamma(-INFINITY))", isnan(tgamma(-inf)), 1);
    expect_int("tgamma(5.0) near 24", fabs(tgamma(5.0) - 24.0) < 1e-12, 1);
    expect_double("pow(0.0, 0.0)", pow(zero, zero), 1.0);
    expect_double("pow(NAN, 0.0)", pow(nan_value, zero), 1.0);
    expect_double("pow(1.0, NAN)", pow(1.0, nan_value), 1.0);
    expect_double("pow(-1.0, INFINITY)", pow(-1.0, inf), 1.0);
    expect_double("pow(0.0, -1.0)", pow(zero, -1.0), INFINITY);
    expect_double("pow(-0.0, -3.0)", pow(negative_zero, -3.0), -INFINITY);
    expect_double("pow(-0.0, 3.0)", pow(negative_zero, 3.0), -0.0);
    expect_double("pow(-0.0, 2.0)", pow(negative_zero, 2.0), 0.0);
    expect_double("pow(-2.0, 3.0)", pow(-2.0, 3.0), -8.0);
    expect_int("isnan(pow(-2.0, 0.5))", isnan(pow(-2.0, 0.5)), 1);
    expect_double("pow(INFINITY, 2.0)", pow(inf, 2.0), INFINITY);
    expect_double("pow(-INFINITY, 3.0)", pow(-inf, 3.0), -INFINITY);
    expect_double("pow(-INFINITY, -3.0)", pow(-inf, -3.0), -0.0);
    expect_double("pow(2.0, INFINITY)", pow(2.0, inf), INFINITY);
    expect_double("pow(0.5, INFINITY)", pow(0.5, inf), 0.0);
    expect_int("isnan(nan(""))", isnan(nan("")), 1);
    expect_int("ilogb(0.0)", ilogb(zero), -2147483647 - 1);
    expect_int("ilogb(INFINITY)", ilogb(inf), 2147483647);
    expect_int("ilogb(NAN)", ilogb(nan_value), -2147483647 - 1);
    expect_double("logb(0.0)", logb(zero), -INFINITY);
    expect_double("logb(INFINITY)", logb(inf), INFINITY);

    {
        int exponent = 12345;
        volatile double input = inf;
        double mantissa = frexp(input, &exponent);

        expect_int("frexp(INFINITY) exponent", exponent, 0);
        expect_double("frexp(INFINITY) mantissa", mantissa, INFINITY);
    }
    {
        double integral = 12345.0;
        volatile double input = inf;
        double fraction = modf(input, &integral);

        expect_double("modf(INFINITY) integral", integral, INFINITY);
        expect_double("modf(INFINITY) fraction", fraction, 0.0);
    }

    /* float variants */
    expect_float("roundf(0.5)", roundf(0.5f), 1.0f);
    expect_float("roundf(-0.5)", roundf(-0.5f), -1.0f);
    expect_float("roundf(-0.0)", roundf(float_negative_zero), -0.0f);
    expect_float("truncf(-0.0)", truncf(float_negative_zero), -0.0f);
    expect_float("erff(INFINITY)", erff(float_inf), 1.0f);
    expect_float("erfcf(INFINITY)", erfcf(float_inf), 0.0f);
    expect_float("tanhf(INFINITY)", tanhf(float_inf), 1.0f);
    expect_float("sinhf(-0.0)", sinhf(float_negative_zero), -0.0f);
    expect_float("coshf(0.0)", coshf(float_zero), 1.0f);
    expect_float("log1pf(-1.0)", log1pf(-1.0f), -INFINITY);
    expect_float("expm1f(-0.0)", expm1f(float_negative_zero), -0.0f);
    expect_float("cbrtf(-8.0)", cbrtf(-8.0f), -2.0f);
    expect_float("lgammaf(1.0)", lgammaf(1.0f), 0.0f);
    expect_float("tgammaf(5.0)", tgammaf(5.0f), 24.0f);
    expect_float("tgammaf(-0.0)", tgammaf(float_negative_zero), -INFINITY);
    expect_float("asinf(1.0)", asinf(1.0f), 0x1.921fb6p+0f);
    expect_float("acosf(-1.0)", acosf(-1.0f), 0x1.921fb6p+1f);
    expect_float("atanf(0.0)", atanf(float_zero), 0.0f);
    expect_float("exp2f(10.0)", exp2f(10.0f), 1024.0f);
    expect_float("log2f(8.0)", log2f(8.0f), 3.0f);
    expect_float("log10f(1000.0)", log10f(1000.0f), 3.0f);
    expect_float("logbf(0.0)", logbf(float_zero), -INFINITY);
    expect_float("logbf(1.0)", logbf(1.0f), 0.0f);
    expect_int("isnan(nanf(""))", isnan(nanf("")), 1);
    expect_int("isnan(erff(NAN))", isnan(erff(float_nan)), 1);

    /* long double variants */
    {
        volatile long double ld_inf = INFINITY;
        volatile long double ld_nan = NAN;
        volatile long double ld_zero = 0.0L;
        volatile long double ld_negative_zero = -0.0L;

        expect_ld("floorl(-0.0)", floorl(ld_negative_zero),
                  -0.0L);
        expect_ld("ceill(0.5)", ceill(0.5L), 1.0L);
        expect_ld("ceill(-0.5)", ceill(-0.5L), -0.0L);
        expect_ld("truncl(-0.5)", truncl(-0.5L), -0.0L);
        expect_ld("roundl(2.5)", roundl(2.5L), 3.0L);
        expect_ld("roundl(-2.5)", roundl(-2.5L), -3.0L);
        expect_ld("sqrtl(4.0)", sqrtl(4.0L), 2.0L);
        expect_ld("sqrtl(-0.0)", sqrtl(ld_negative_zero), -0.0L);
        expect_ld("fabsl(-3.0)", fabsl(-3.0L), 3.0L);
        expect_ld("fmodl(5.0, INFINITY)", fmodl(5.0L, ld_inf),
                  5.0L);
        expect_ld("fminl(-0.0, 0.0)",
                  fminl(ld_negative_zero, ld_zero), -0.0L);
        expect_ld("fmaxl(-0.0, 0.0)",
                  fmaxl(ld_negative_zero, ld_zero), 0.0L);
        expect_ld("copysignl(1.0, -1.0)",
                  copysignl(1.0L, -1.0L), -1.0L);
        expect_int("isnan(fmodl(5.0, 0.0))",
                   isnan(fmodl(5.0L, ld_zero)), 1);
        expect_int("isnan(sqrtl(-1.0))", isnan(sqrtl(-1.0L)), 1);
        expect_ld("fminl(NAN, 1.0)", fminl(ld_nan, 1.0L), 1.0L);
    }
}

int main(void) {
    test_unary_tables();
    test_pair_tables();
    test_fma_table();
    test_decomposition();
    test_float_tables();
    test_long_double_tables();
    test_special_values();

    if (failures != 0) {
        printf("math_test: %d failure(s)\n", failures);
        return 1;
    }
    printf("math_test: all checks passed\n");
    return 0;
}
