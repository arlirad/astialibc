#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Length modifier for the 64-bit and pointer-width groups.
 *
 * The modifier must match the type the compiler actually uses: on LP64
 * int64_t/intmax_t are long ("l"), but on ILP32 (armv7, i686, riscv32,
 * mips, ppc32, sparc) they are long long ("ll") while long stays 32-bit.
 * A mismatch is silent in the format string and breaks varargs ABI
 * (e.g. dash renders $? through PRIdMAX).  __INT64_MAX__ etc. are
 * compiler-provided, so compare their values with __LONG_MAX__. */
#if __INT64_MAX__ == __LONG_MAX__
#define ASTIA_PRI64 "l"
#else
#define ASTIA_PRI64 "ll"
#endif

#if __INTMAX_MAX__ == __LONG_MAX__
#define ASTIA_PRIMAX "l"
#else
#define ASTIA_PRIMAX "ll"
#endif

#if __INTPTR_MAX__ == __INT_MAX__
#define ASTIA_PRIPTR ""
#elif __INTPTR_MAX__ == __LONG_MAX__
#define ASTIA_PRIPTR "l"
#else
#define ASTIA_PRIPTR "ll"
#endif

#define PRId8 "d"
#define PRId16 "d"
#define PRId32 "d"
#define PRId64 ASTIA_PRI64 "d"
#define PRIi8 "d"
#define PRIi16 "d"
#define PRIi32 "d"
#define PRIi64 ASTIA_PRI64 "i"
#define PRIo8 "o"
#define PRIo16 "o"
#define PRIo32 "o"
#define PRIo64 ASTIA_PRI64 "o"
#define PRIu8 "u"
#define PRIu16 "u"
#define PRIu32 "u"
#define PRIu64 ASTIA_PRI64 "u"
#define PRIx8 "x"
#define PRIx16 "x"
#define PRIx32 "x"
#define PRIx64 ASTIA_PRI64 "x"
#define PRIX8 "X"
#define PRIX16 "X"
#define PRIX32 "X"
#define PRIX64 ASTIA_PRI64 "X"
#define PRIdLEAST8 PRId8
#define PRIdLEAST16 PRId16
#define PRIdLEAST32 PRId32
#define PRIdLEAST64 PRId64
#define PRIiLEAST8 PRIi8
#define PRIiLEAST16 PRIi16
#define PRIiLEAST32 PRIi32
#define PRIiLEAST64 PRIi64
#define PRIoLEAST8 PRIo8
#define PRIoLEAST16 PRIo16
#define PRIoLEAST32 PRIo32
#define PRIoLEAST64 PRIo64
#define PRIuLEAST8 PRIu8
#define PRIuLEAST16 PRIu16
#define PRIuLEAST32 PRIu32
#define PRIuLEAST64 PRIu64
#define PRIxLEAST8 PRIx8
#define PRIxLEAST16 PRIx16
#define PRIxLEAST32 PRIx32
#define PRIxLEAST64 PRIx64
#define PRIXLEAST8 PRIX8
#define PRIXLEAST16 PRIX16
#define PRIXLEAST32 PRIX32
#define PRIXLEAST64 PRIX64
#define PRIdFAST8 PRId8
#define PRIdFAST16 PRId16
#define PRIdFAST32 PRId32
#define PRIdFAST64 PRId64
#define PRIiFAST8 PRIi8
#define PRIiFAST16 PRIi16
#define PRIiFAST32 PRIi32
#define PRIiFAST64 PRIi64
#define PRIoFAST8 PRIo8
#define PRIoFAST16 PRIo16
#define PRIoFAST32 PRIo32
#define PRIoFAST64 PRIo64
#define PRIuFAST8 PRIu8
#define PRIuFAST16 PRIu16
#define PRIuFAST32 PRIu32
#define PRIuFAST64 PRIu64
#define PRIxFAST8 PRIx8
#define PRIxFAST16 PRIx16
#define PRIxFAST32 PRIx32
#define PRIxFAST64 PRIx64
#define PRIXFAST8 PRIX8
#define PRIXFAST16 PRIX16
#define PRIXFAST32 PRIX32
#define PRIXFAST64 PRIX64
#define PRIdMAX ASTIA_PRIMAX "d"
#define PRIiMAX ASTIA_PRIMAX "i"
#define PRIoMAX ASTIA_PRIMAX "o"
#define PRIuMAX ASTIA_PRIMAX "u"
#define PRIxMAX ASTIA_PRIMAX "x"
#define PRIXMAX ASTIA_PRIMAX "X"
#define PRIdPTR ASTIA_PRIPTR "d"
#define PRIiPTR ASTIA_PRIPTR "i"
#define PRIoPTR ASTIA_PRIPTR "o"
#define PRIuPTR ASTIA_PRIPTR "u"
#define PRIxPTR ASTIA_PRIPTR "x"
#define PRIXPTR ASTIA_PRIPTR "X"
#define SCNd8 "d"
#define SCNd16 "d"
#define SCNd32 "d"
#define SCNd64 ASTIA_PRI64 "d"
#define SCNi8 "i"
#define SCNi16 "i"
#define SCNi32 "i"
#define SCNi64 ASTIA_PRI64 "i"
#define SCNu8 "u"
#define SCNu16 "u"
#define SCNu32 "u"
#define SCNu64 ASTIA_PRI64 "u"
#define SCNo8 "o"
#define SCNo16 "o"
#define SCNo32 "o"
#define SCNo64 ASTIA_PRI64 "o"
#define SCNx8 "x"
#define SCNx16 "x"
#define SCNx32 "x"
#define SCNx64 ASTIA_PRI64 "x"
#define SCNdLEAST8 SCNd8
#define SCNdLEAST16 SCNd16
#define SCNdLEAST32 SCNd32
#define SCNdLEAST64 SCNd64
#define SCNiLEAST8 SCNi8
#define SCNiLEAST16 SCNi16
#define SCNiLEAST32 SCNi32
#define SCNiLEAST64 SCNi64
#define SCNuLEAST8 SCNu8
#define SCNuLEAST16 SCNu16
#define SCNuLEAST32 SCNu32
#define SCNuLEAST64 SCNu64
#define SCNoLEAST8 SCNo8
#define SCNoLEAST16 SCNo16
#define SCNoLEAST32 SCNo32
#define SCNoLEAST64 SCNo64
#define SCNxLEAST8 SCNx8
#define SCNxLEAST16 SCNx16
#define SCNxLEAST32 SCNx32
#define SCNxLEAST64 SCNx64
#define SCNdFAST8 SCNd8
#define SCNdFAST16 SCNd16
#define SCNdFAST32 SCNd32
#define SCNdFAST64 SCNd64
#define SCNiFAST8 SCNi8
#define SCNiFAST16 SCNi16
#define SCNiFAST32 SCNi32
#define SCNiFAST64 SCNi64
#define SCNuFAST8 SCNu8
#define SCNuFAST16 SCNu16
#define SCNuFAST32 SCNu32
#define SCNuFAST64 SCNu64
#define SCNoFAST8 SCNo8
#define SCNoFAST16 SCNo16
#define SCNoFAST32 SCNo32
#define SCNoFAST64 SCNo64
#define SCNxFAST8 SCNx8
#define SCNxFAST16 SCNx16
#define SCNxFAST32 SCNx32
#define SCNxFAST64 SCNx64
#define SCNdMAX ASTIA_PRIMAX "d"
#define SCNiMAX ASTIA_PRIMAX "i"
#define SCNuMAX ASTIA_PRIMAX "u"
#define SCNoMAX ASTIA_PRIMAX "o"
#define SCNxMAX ASTIA_PRIMAX "x"
#define SCNdPTR ASTIA_PRIPTR "d"
#define SCNiPTR ASTIA_PRIPTR "i"
#define SCNuPTR ASTIA_PRIPTR "u"
#define SCNoPTR ASTIA_PRIPTR "o"
#define SCNxPTR ASTIA_PRIPTR "x"

typedef struct {
    intmax_t quot;
    intmax_t rem;
} imaxdiv_t;

intmax_t  imaxabs(intmax_t value);
imaxdiv_t imaxdiv(intmax_t numerator, intmax_t denominator);
intmax_t  strtoimax(const char* string, char** end, int base);
uintmax_t strtoumax(const char* string, char** end, int base);

#ifdef __cplusplus
}
#endif
