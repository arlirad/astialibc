#include <stdint.h>

/*
 * SPARC soft-quad helpers.
 *
 * clang's SPARC ABI keeps 128-bit long double, but the sparc-elf libgcc ships
 * no soft-quad routines (its long double is 64-bit).  The V8 FPU covers the
 * arithmetic instructions, selected by -mhard-quad-float; conversions and
 * comparisons have no hardware form here, so they trap loudly instead of
 * resolving to address zero.  A real soft-quad runtime (or a 64-bit long
 * double ABI) replaces this file.
 */
#define ASTIA_QUAD_STUB(name, parameters, ...) \
    name parameters {                          \
        __VA_ARGS__;                           \
        __builtin_trap();                      \
    }

ASTIA_QUAD_STUB(double _Q_qtod, (long double value), (void) value)
ASTIA_QUAD_STUB(float _Q_qtos, (long double value), (void) value)
ASTIA_QUAD_STUB(unsigned long long _Q_qtoull, (long double value), (void) value)
ASTIA_QUAD_STUB(long double _Q_ulltoq, (unsigned long long value), (void) value)
ASTIA_QUAD_STUB(long double _Q_dtoq, (double value), (void) value)
ASTIA_QUAD_STUB(int _Q_feq, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(int _Q_fne, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(int _Q_fgt, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(int _Q_flt, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(long double _Q_add, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(long double _Q_mul, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(long double _Q_div, (long double first, long double second), (void) first,
                (void) second)
ASTIA_QUAD_STUB(int _Q_cmp, (long double first, long double second), (void) first,
                (void) second)
