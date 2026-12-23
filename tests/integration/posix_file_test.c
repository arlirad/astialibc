#include "support/check.h"
#include <sys/stat.h>

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    char name[] = "/tmp/astia-posix-XXXXXX";

    struct stat value;

    int fd = mkstemp(name);

    CHECK(fd >= 0);

    if (fd >= 0) {
        CHECK(ftruncate(fd, 4096) == 0);
        CHECK(fstat(fd, &value) == 0 && value.st_size == 4096);
        CHECK(ftruncate(fd, 7) == 0);
        CHECK(fstat(fd, &value) == 0 && value.st_size == 7);
        CHECK(close(fd) == 0);
        CHECK(unlink(name) == 0);
    }

    CHECK(sysconf(_SC_PAGESIZE) == 4096);
    CHECK(sysconf(_SC_MAPPED_FILES) > 0);
    CHECK(_POSIX_MEMORY_PROTECTION == 200809L);
    CHECK(sysconf(_SC_MEMORY_PROTECTION) == 200809L);
    CHECK(sysconf(_SC_CLK_TCK) == 100);
    CHECK(sysconf(_SC_OPEN_MAX) == 64);
    CHECK(sysconf(_SC_CHILD_MAX) == 64);
    CHECK(sysconf(_SC_HOST_NAME_MAX) == HOST_NAME_MAX);
    CHECK(sysconf(_SC_CLOCK_SELECTION) == 1);
    CHECK(sysconf(_SC_MONOTONIC_CLOCK) == 1);
    CHECK(sysconf(_SC_CPUTIME) == -1);
    CHECK(sysconf(_SC_THREAD_PROCESS_SHARED) == -1);
    CHECK(ASTIA_SIGQUEUE_MAX == 32);
    CHECK(ASTIA_SIGRT_COUNT == 31);
    CHECK(sysconf(_SC_SIGQUEUE_MAX) == ASTIA_SIGQUEUE_MAX);
    CHECK(sysconf(_SC_REALTIME_SIGNALS) == ASTIA_SIGRT_COUNT);

    errno = 0;

    CHECK(sysconf(-1) == -1 && errno == EINVAL);

    return fails != 0;
}
