#define _POSIX_C_SOURCE 200809L

/*
 * fcntl() record locks through the host port: set, query, replace and clear
 * a range on a real file.  The multi-process conflict rules live in the
 * kernel; this checks the userspace translation and the struct layout.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static int fails;

#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            fails++;                                                        \
        }                                                                   \
    } while (0)

#define PATH "/tmp/astia_fcntl_lock_test.dat"

int main(void) {
    int fd = open(PATH, O_RDWR | O_CREAT | O_TRUNC, 0644);

    CHECK(fd >= 0);

    if (fd < 0)
        return 1;

    struct flock lock = {
        .l_type = F_WRLCK, .l_whence = SEEK_SET, .l_start = 0, .l_len = 0};

    CHECK(fcntl(fd, F_SETLK, &lock) == 0);

    struct flock query = {
        .l_type = F_WRLCK, .l_whence = SEEK_SET, .l_start = 0, .l_len = 0};

    CHECK(fcntl(fd, F_GETLK, &query) == 0);
    CHECK(query.l_type == F_UNLCK);

    struct flock read = {
        .l_type = F_RDLCK, .l_whence = SEEK_SET, .l_start = 4, .l_len = 8};

    CHECK(fcntl(fd, F_SETLK, &read) == 0);

    struct flock unlock = {
        .l_type = F_UNLCK, .l_whence = SEEK_SET, .l_start = 0, .l_len = 16};

    CHECK(fcntl(fd, F_SETLK, &unlock) == 0);

    struct flock invalid = {.l_type = 7, .l_whence = SEEK_SET, .l_start = 0, .l_len = 1};

    CHECK(fcntl(fd, F_SETLK, &invalid) == -1);
    CHECK(errno == EINVAL);

    CHECK(fcntl(fd, F_SETLK, NULL) == -1);

    CHECK(close(fd) == 0);
    CHECK(unlink(PATH) == 0);

    return fails == 0 ? 0 : 1;
}
