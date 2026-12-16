#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static int failures;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main(void) {
    const char* path = "/tmp/astia-fsync-test";

    int fd;
    int pipe_fds[2];
    int pipe_result;

    (void) unlink(path);

    fd = open(path, O_CREAT | O_RDWR | O_TRUNC, 0600);

    CHECK(fd >= 0);

    if (fd >= 0) {
        CHECK(write(fd, "sync", 4) == 4);
        CHECK(fsync(fd) == 0);
        CHECK(close(fd) == 0);
    }

    fd = open(path, O_RDONLY, 0);

    CHECK(fd >= 0);

    if (fd >= 0) {
        CHECK(fsync(fd) == 0);
        CHECK(close(fd) == 0);
    }

    errno = 0;

    CHECK(fsync(-1) == -1 && errno == EBADF);

    pipe_result = pipe(pipe_fds);

    CHECK(pipe_result == 0);

    if (pipe_result == 0) {
        errno = 0;

        CHECK(fsync(pipe_fds[1]) == -1 && errno == EINVAL);
        CHECK(close(pipe_fds[0]) == 0);
        CHECK(close(pipe_fds[1]) == 0);
    }

    fd = open(path, O_RDWR, 0);

    CHECK(fd >= 0);

    if (fd >= 0) {
        CHECK(write(fd, "data", 4) == 4);
        CHECK(fdatasync(fd) == 0);
        CHECK(close(fd) == 0);
    }

    errno = 0;

    CHECK(fdatasync(-1) == -1 && errno == EBADF);

    pipe_result = pipe(pipe_fds);

    CHECK(pipe_result == 0);

    if (pipe_result == 0) {
        errno = 0;

        CHECK(fdatasync(pipe_fds[1]) == -1 && errno == EINVAL);
        CHECK(close(pipe_fds[0]) == 0);
        CHECK(close(pipe_fds[1]) == 0);
    }

    CHECK(unlink(path) == 0);

    fd = open(path, O_CREAT | O_RDWR | O_TRUNC, 0600);

    CHECK(fd >= 0);

    if (fd >= 0) {
        char buffer[4] = {0};

        CHECK(write(fd, "abc", 3) == 3);
        CHECK(fallocate(fd, 0, 0, 4096) == 0);
        CHECK(lseek(fd, 0, SEEK_SET) == 0);
        CHECK(read(fd, buffer, 3) == 3 && buffer[0] == 'a' && buffer[1] == 'b' &&
              buffer[2] == 'c');
        CHECK(posix_fallocate(fd, 0, 8192) == 0);
        CHECK(posix_fallocate(fd, -1, 1) == EINVAL);
        CHECK(close(fd) == 0);
    }

    errno = 0;

    CHECK(fallocate(-1, 0, 0, 4096) == -1 && errno == EBADF);

    CHECK(unlink(path) == 0);

    return failures != 0;
}
