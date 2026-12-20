#include "support/check.h"
#include <sys/time.h>

#include <errno.h>
#include <stdio.h>

/* tv_sec must be wide enough for time_t: on ILP32 the old `long` form was
 * 32 bits and could not carry the Y2038-safe value gnulib's timeval
 * replacement requires. */
_Static_assert(sizeof(((struct timeval*) 0)->tv_sec) == sizeof(time_t),
               "timeval.tv_sec must hold time_t");
_Static_assert(sizeof(((struct timeval*) 0)->tv_usec) == sizeof(suseconds_t),
               "timeval.tv_usec must hold suseconds_t");

extern int __astia_time_host_clock_error;
extern int __astia_time_host_clock_id;

int main(void) {
    struct timeval  value = {7, 8};
    struct timezone zone  = {1, 2};

    __astia_time_host_clock_error = 0;

    errno = 0;

    CHECK(gettimeofday(NULL, NULL) == 0);
    CHECK(__astia_time_host_clock_id == CLOCK_REALTIME);

    __astia_time_host_clock_id = -1;

    CHECK(gettimeofday(NULL, &zone) == 0);
    CHECK(__astia_time_host_clock_id == CLOCK_REALTIME);
    CHECK(zone.tz_minuteswest == 1 && zone.tz_dsttime == 2);

    errno = 0;

    CHECK(gettimeofday(&value, NULL) == 0);
    CHECK(value.tv_sec > 0);
    CHECK(value.tv_usec >= 0 && value.tv_usec < 1000000);

    value = (struct timeval){7, 8};

    CHECK(gettimeofday(&value, &zone) == 0);
    CHECK(value.tv_sec > 0);
    CHECK(value.tv_usec >= 0 && value.tv_usec < 1000000);
    CHECK(zone.tz_minuteswest == 1 && zone.tz_dsttime == 2);

    __astia_time_host_clock_error = -EFAULT;

    value = (struct timeval){7, 8};

    /* A clock failure is reported and never masked by a null timeval; the
     * caller's buffer stays untouched. */
    errno = 0;

    CHECK(gettimeofday(NULL, NULL) == -1 && errno == EFAULT);

    errno = 0;

    CHECK(gettimeofday(&value, NULL) == -1 && errno == EFAULT);
    CHECK(value.tv_sec == 7 && value.tv_usec == 8);

    __astia_time_host_clock_error = 0;

    puts("gettimeofday tests ok");

    return fails != 0;
}
