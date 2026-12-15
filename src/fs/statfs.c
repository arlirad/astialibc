#include <sys/statfs.h>
#include <sys/statvfs.h>

#include <errno.h>

/* Astia's filesystem accounting is the statvfs one; statfs is the Linux
   spelling portable code looks for. */
static void fill_statfs(struct statfs* value, const struct statvfs* info) {
    *value           = (struct statfs){0};
    value->f_type    = 0;
    value->f_bsize   = (long) info->f_bsize;
    value->f_blocks  = info->f_blocks;
    value->f_bfree   = info->f_bfree;
    value->f_bavail  = info->f_bavail;
    value->f_files   = info->f_files;
    value->f_ffree   = info->f_ffree;
    value->f_fsid    = (long) info->f_fsid;
    value->f_namelen = (long) info->f_namemax;
    value->f_frsize  = (long) info->f_frsize;
    value->f_flags   = (long) info->f_flag;
}

int statfs(const char* path, struct statfs* value) {
    if (value == NULL) {
        errno = EFAULT;

        return -1;
    }

    struct statvfs info;

    if (statvfs(path, &info) != 0)
        return -1;

    fill_statfs(value, &info);

    return 0;
}

int fstatfs(int fd, struct statfs* value) {
    if (value == NULL) {
        errno = EFAULT;

        return -1;
    }

    struct statvfs info;

    if (fstatvfs(fd, &info) != 0)
        return -1;

    fill_statfs(value, &info);

    return 0;
}
