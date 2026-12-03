#include <sys/stat.h>
#include <sys/statvfs.h>

#include <errno.h>

/* No filesystem keeps per-volume block accounting yet; report a synthetic
   large volume while still validating the path or descriptor the caller
   named. */
static void fill(struct statvfs* buffer) {
    const unsigned long block_size = 4096;
    const unsigned long blocks     = 1024 * 1024;

    buffer->f_bsize   = block_size;
    buffer->f_frsize  = block_size;
    buffer->f_blocks  = blocks;
    buffer->f_bfree   = blocks / 2;
    buffer->f_bavail  = blocks / 2;
    buffer->f_files   = 0;
    buffer->f_ffree   = 0;
    buffer->f_favail  = 0;
    buffer->f_fsid    = 0;
    buffer->f_flag    = 0;
    buffer->f_namemax = 255;
}

int statvfs(const char* path, struct statvfs* buffer) {
    struct stat status;

    if (buffer == NULL) {
        errno = EFAULT;

        return -1;
    }

    if (path == NULL || stat(path, &status) != 0)
        return -1;

    fill(buffer);

    return 0;
}

int fstatvfs(int fd, struct statvfs* buffer) {
    struct stat status;

    if (buffer == NULL) {
        errno = EFAULT;

        return -1;
    }

    if (fstat(fd, &status) != 0)
        return -1;

    fill(buffer);

    return 0;
}
