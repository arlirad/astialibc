#include "support/check.h"
#include <sys/times.h>

#include <inttypes.h>
#include <math.h>
#include <memory.h>
#include <stdio.h>
#include <unistd.h>

int main(void) {
    char*      end;
    imaxdiv_t  quotient = imaxdiv(17, 5);
    struct tms usage;
    clock_t    ticks = times(&usage);
    /* Exported entry points must stay declared, whatever the caller's
     * feature-test macros are. */
    int (*truncate_fn)(const char*, off_t)        = truncate;
    int (*ftruncate_fn)(int, off_t)               = ftruncate;
    long int (*lrint_fn)(double)                  = lrint;
    long long int (*llrint_fn)(double)            = llrint;

    CHECK(FILENAME_MAX > 0);
    CHECK(sizeof(intmax_t) == 8 && sizeof(uintmax_t) == 8);
    CHECK(imaxabs(-7) == 7 && quotient.quot == 3 && quotient.rem == 2);
    CHECK(strtoimax("-123x", &end, 10) == -123 && *end == 'x');
    CHECK(strtoumax("456x", &end, 10) == 456 && *end == 'x');
    CHECK(ticks >= 0 && usage.tms_utime >= 0 && usage.tms_stime >= 0);
    CHECK(usage.tms_cutime == 0 && usage.tms_cstime == 0);
    CHECK(truncate_fn != 0 && ftruncate_fn != 0 && lrint_fn != 0 && llrint_fn != 0);

    return fails != 0;
}
