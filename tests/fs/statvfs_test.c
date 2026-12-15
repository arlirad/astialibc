#include <sys/statvfs.h>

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
    struct statvfs value;

    CHECK(statvfs("/", &value) == 0);
    CHECK(value.f_bsize > 0 && value.f_frsize > 0);
    CHECK(value.f_blocks >= value.f_bfree);
    CHECK(value.f_bavail <= value.f_bfree);
    CHECK(value.f_namemax > 0);
    CHECK(ST_RDONLY == 1 && ST_NOSUID == 2);
    CHECK(ST_NOATIME == 1024 && ST_RELATIME == 4096);

    errno = 0;

    CHECK(statvfs("/no/such/astia/path", &value) == -1 && errno == ENOENT);

    errno = 0;

    CHECK(statvfs("/", NULL) == -1 && errno == EFAULT);
    CHECK(fstatvfs(STDOUT_FILENO, NULL) == -1 && errno == EFAULT);

    const int fd = open("/dev/null", O_RDONLY);

    CHECK(fd >= 0);
    CHECK(fstatvfs(fd, &value) == 0);
    CHECK(value.f_bsize > 0);

    if (fd >= 0)
        close(fd);

    errno = 0;

    CHECK(fstatvfs(-1, &value) == -1 && errno == EBADF);

    if (failures != 0) {
        printf("statvfs: %d failure(s)\n", failures);

        return 1;
    }

    puts("statvfs: ok");

    return 0;
}
