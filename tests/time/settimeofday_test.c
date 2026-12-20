#include "support/check.h"
#include <sys/time.h>

#include <errno.h>
#include <stdio.h>
#include <time.h>

extern int     __astia_time_host_set_clock_id;
extern int64_t __astia_time_host_set_sec;
extern int64_t __astia_time_host_set_nsec;

int main(void) {
    struct timeval  value = {1767225600, 0};
    struct timezone zone  = {0, 0};

    errno = 0;

    CHECK(settimeofday(NULL, &zone) == -1 && errno == EINVAL);

    value.tv_usec = 1000000;

    errno = 0;

    CHECK(settimeofday(&value, NULL) == -1 && errno == EINVAL);

    value.tv_usec = -1;

    errno = 0;

    CHECK(settimeofday(&value, NULL) == -1 && errno == EINVAL);

    value.tv_usec = 999999;

    errno = 0;

    CHECK(settimeofday(&value, &zone) == 0);
    CHECK(__astia_time_host_set_clock_id == CLOCK_REALTIME);
    CHECK(__astia_time_host_set_sec == 1767225600);
    CHECK(__astia_time_host_set_nsec == 999999000);

    /* Seconds past the 32-bit range survive the struct and the conversion
     * to the kernel's int64 timespec: this is the Y2038 shape. */
    value.tv_sec  = 4102444800; /* 2100-01-01 */
    value.tv_usec = 123456;

    CHECK(settimeofday(&value, NULL) == 0);
    CHECK(__astia_time_host_set_sec == 4102444800);
    CHECK(__astia_time_host_set_nsec == 123456000);

    value.tv_sec  = -1;
    value.tv_usec = 0;

    errno = 0;

    CHECK(settimeofday(&value, NULL) == -1 && errno == EINVAL);

    puts("settimeofday tests ok");

    return fails != 0;
}
