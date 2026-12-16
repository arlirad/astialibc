#include <sys/time.h>

#include <errno.h>
#include <stdio.h>
#include <time.h>

static int fails;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++fails;                                                    \
        }                                                               \
    } while (0)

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

    puts("settimeofday tests ok");

    return fails != 0;
}
