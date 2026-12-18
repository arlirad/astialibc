/* ppc32 IBM double-double conversions that clang lowers to the TF names.
 *
 * clang keeps long double in a 128-bit container on ppc32 even though the
 * format is IBM double-double, and lowers long long <-> long double
 * conversions to __floatditf/__fixunstfdi.  The soft-fp TF implementations
 * assume IEEE binary128, so they interpret the container wrongly; these are
 * the double-double-aware versions (Porter's specification).
 */
#include <stdint.h>

typedef union {
    struct {
        double high;
        double low;
    } parts;

    long double value;
} ppc32_double_double;

long double __floatditf(long long value) {
    ppc32_double_double result;

    const int                negative  = value < 0;
    const unsigned long long magnitude = negative
                                             ? (unsigned long long) (-(value + 1)) + 1ULL
                                             : (unsigned long long) value;

    result.parts.high = (double) magnitude;
    result.parts.low  = (double) (magnitude - (unsigned long long) result.parts.high);

    if (negative) {
        result.parts.high = -result.parts.high;
        result.parts.low  = -result.parts.low;
    }

    return result.value;
}

unsigned long long __fixunstfdi(long double value) {
    const ppc32_double_double input = {.value = value};

    if (!(input.parts.high > 0.0))
        return 0;

    /* A double >= 2^64 cannot be converted; saturate instead of UB. */
    if (input.parts.high >= 18446744073709551616.0)
        return ~0ULL;

    unsigned long long result   = (unsigned long long) input.parts.high;
    const double       fraction = (input.parts.high - (double) result) + input.parts.low;

    if (fraction >= 1.0) {
        const unsigned long long extra = (unsigned long long) fraction;

        if (result > ~0ULL - extra)
            return ~0ULL;

        result += extra;
    }

    return result;
}
