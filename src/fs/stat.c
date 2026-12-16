#include "internal/file_port.h"
#include <sys/stat.h>
#include <sys/time.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static int fail(long rc) {
    errno = (int) -rc;

    return -1;
}

static int finish(const astia_stat* value, struct stat* result) {
    if (value == NULL || result == NULL) {
        errno = EFAULT;

        return -1;
    }

    *result = (struct stat){0};

    result->st_dev     = (unsigned long) value->dev;
    result->st_ino     = (unsigned long) value->ino;
    result->st_mode    = (mode_t) value->mode;
    result->st_nlink   = (unsigned long) value->nlink;
    result->st_uid     = value->uid;
    result->st_gid     = value->gid;
    result->st_rdev    = (unsigned long) value->rdev;
    result->st_size    = (off_t) value->size;
    result->st_blksize = 512;
    result->st_blocks  = (long) value->blocks;
    result->st_atim =
        (struct timespec){(time_t) value->atime_sec, (long) value->atime_nsec};
    result->st_mtim =
        (struct timespec){(time_t) value->mtime_sec, (long) value->mtime_nsec};
    result->st_ctim =
        (struct timespec){(time_t) value->ctime_sec, (long) value->ctime_nsec};

    return 0;
}

int stat(const char* path, struct stat* result) {
    if (path == NULL || result == NULL) {
        errno = EFAULT;

        return -1;
    }

    astia_stat value;

    long rc = __astia_fio_stat(path, &value, sizeof value);

    return rc < 0 ? fail(rc) : finish(&value, result);
}

int lstat(const char* path, struct stat* result) {
    if (path == NULL || result == NULL) {
        errno = EFAULT;

        return -1;
    }

    astia_stat value;

    long rc = __astia_fio_lstat(path, &value, sizeof value);

    return rc < 0 ? fail(rc) : finish(&value, result);
}

int fstat(int fd, struct stat* result) {
    if (result == NULL) {
        errno = EFAULT;

        return -1;
    }

    astia_stat value;

    long rc = __astia_fio_fstat(fd, &value, sizeof value);

    return rc < 0 ? fail(rc) : finish(&value, result);
}

int fstatat(int dirfd, const char* path, struct stat* result, int flags) {
    if (path == NULL || result == NULL) {
        errno = EFAULT;

        return -1;
    }

    astia_stat value;

    long rc = __astia_fio_statat(dirfd, path, &value, sizeof value, flags);

    return rc < 0 ? fail(rc) : finish(&value, result);
}

int chmod(const char* path, mode_t mode) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    /* Callers routinely pass a full st_mode, file type bits included; only
     * the permission bits name the new mode. */
    long rc = __astia_fio_chmod(path, (int) (mode & 07777));

    return rc < 0 ? fail(rc) : 0;
}

int fchmod(int fd, mode_t mode) {
    if (fd < 0) {
        errno = EBADF;

        return -1;
    }

    long rc = __astia_fio_fchmod(fd, (int) (mode & 07777));

    return rc < 0 ? fail(rc) : 0;
}

int chown(const char* path, uid_t owner, gid_t group) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_chown(path, owner, group, 0);

    return rc < 0 ? fail(rc) : 0;
}

int lchown(const char* path, uid_t owner, gid_t group) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_chown(path, owner, group, 1);

    return rc < 0 ? fail(rc) : 0;
}

int fchown(int fd, uid_t owner, gid_t group) {
    if (fd < 0) {
        errno = EBADF;

        return -1;
    }

    long rc = __astia_fio_fchown(fd, owner, group);

    return rc < 0 ? fail(rc) : 0;
}

int fchmodat(int dirfd, const char* path, mode_t mode, int flags) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    if ((flags & ~AT_SYMLINK_NOFOLLOW) != 0) {
        errno = EINVAL;

        return -1;
    }

    long rc = __astia_fio_fchmodat(dirfd, path, (int) (mode & 07777),
                                   (flags & AT_SYMLINK_NOFOLLOW) != 0);

    return rc < 0 ? fail(rc) : 0;
}

int lchmod(const char* path, mode_t mode) {
    return fchmodat(AT_FDCWD, path, mode, AT_SYMLINK_NOFOLLOW);
}

int fchownat(int dirfd, const char* path, uid_t owner, gid_t group, int flags) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    if ((flags & ~AT_SYMLINK_NOFOLLOW) != 0) {
        errno = EINVAL;

        return -1;
    }

    long rc = __astia_fio_fchownat(dirfd, path, owner, group,
                                   (flags & AT_SYMLINK_NOFOLLOW) != 0);

    return rc < 0 ? fail(rc) : 0;
}

int utimensat(int dirfd, const char* path, const struct timespec times[2], int flags) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    if ((flags & ~AT_SYMLINK_NOFOLLOW) != 0) {
        errno = EINVAL;

        return -1;
    }

    struct astia_timespec        value[2];
    const struct astia_timespec* requested = NULL;

    if (times != NULL) {
        value[0].tv_sec  = (int64_t) times[0].tv_sec;
        value[0].tv_nsec = (int64_t) times[0].tv_nsec;
        value[1].tv_sec  = (int64_t) times[1].tv_sec;
        value[1].tv_nsec = (int64_t) times[1].tv_nsec;
        requested        = value;
    }

    long rc = __astia_fio_utimensat(dirfd, path, requested, flags);

    return rc < 0 ? fail(rc) : 0;
}

int futimens(int fd, const struct timespec times[2]) {
    if (fd < 0) {
        errno = EBADF;

        return -1;
    }

    struct astia_timespec        value[2];
    const struct astia_timespec* requested = NULL;

    if (times != NULL) {
        for (int index = 0; index < 2; ++index) {
            const long nsec = times[index].tv_nsec;

            if (nsec != UTIME_NOW && nsec != UTIME_OMIT &&
                (nsec < 0 || nsec >= 1000000000L)) {
                errno = EINVAL;

                return -1;
            }

            value[index].tv_sec  = (int64_t) times[index].tv_sec;
            value[index].tv_nsec = (int64_t) nsec;
        }

        requested = value;
    }

    /* The null path is the kernel's futimens form: the descriptor names
       the file. */
    long rc = __astia_fio_utimensat(fd, NULL, requested, 0);

    return rc < 0 ? fail(rc) : 0;
}

int utime(const char* path, const struct utimbuf* value) {
    if (value == NULL)
        return utimensat(AT_FDCWD, path, NULL, 0);

    struct timespec times[2] = {
        {value->actime, 0},
        {value->modtime, 0},
    };

    return utimensat(AT_FDCWD, path, times, 0);
}

int utimes(const char* path, const struct timeval times[2]) {
    if (times == NULL)
        return utimensat(AT_FDCWD, path, NULL, 0);

    struct timespec value[2] = {
        {times[0].tv_sec, times[0].tv_usec * 1000},
        {times[1].tv_sec, times[1].tv_usec * 1000},
    };

    return utimensat(AT_FDCWD, path, value, 0);
}

int lutimes(const char* path, const struct timeval times[2]) {
    if (times == NULL)
        return utimensat(AT_FDCWD, path, NULL, AT_SYMLINK_NOFOLLOW);

    struct timespec value[2] = {
        {times[0].tv_sec, times[0].tv_usec * 1000},
        {times[1].tv_sec, times[1].tv_usec * 1000},
    };

    return utimensat(AT_FDCWD, path, value, AT_SYMLINK_NOFOLLOW);
}

int futimesat(int dirfd, const char* path, const struct timeval times[2]) {
    if (times == NULL)
        return utimensat(dirfd, path, NULL, 0);

    struct timespec value[2] = {
        {times[0].tv_sec, times[0].tv_usec * 1000},
        {times[1].tv_sec, times[1].tv_usec * 1000},
    };

    return utimensat(dirfd, path, value, 0);
}

int mkdir(const char* path, mode_t mode) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_mkdir(path, (int) mode);

    return rc < 0 ? fail(rc) : 0;
}

int mkdirat(int dirfd, const char* path, mode_t mode) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_mkdirat(dirfd, path, (int) mode);

    return rc < 0 ? fail(rc) : 0;
}

int mkfifo(const char* path, mode_t mode) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_mkfifo(path, (int) (S_IFIFO | (mode & 07777)));

    return rc < 0 ? fail(rc) : 0;
}

int mkfifoat(int dirfd, const char* path, mode_t mode) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_mkfifoat(dirfd, path, (int) (S_IFIFO | (mode & 07777)));

    return rc < 0 ? fail(rc) : 0;
}

int mknodat(int dirfd, const char* path, mode_t mode, dev_t device) {
    (void) device;

    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    const mode_t type = mode & S_IFMT;

    if (type == 0 || type == S_IFREG) {
        const int fd = openat(dirfd, path, O_CREAT | O_EXCL | O_WRONLY, mode & 07777);

        if (fd < 0)
            return -1;

        (void) close(fd);

        return 0;
    }

    if (type == S_IFIFO)
        return mkfifoat(dirfd, path, mode & 07777);

    /* Character, block and socket nodes need a major/minor identity the VFS
       does not have; /dev nodes are published by devfs, not created here. */
    errno = EPERM;

    return -1;
}

int mknod(const char* path, mode_t mode, dev_t device) {
    return mknodat(AT_FDCWD, path, mode, device);
}

int unlink(const char* path) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_unlink(path, 0);

    return rc < 0 ? fail(rc) : 0;
}

int unlinkat(int dirfd, const char* path, int flags) {
    if (path == NULL || (flags & ~0x200) != 0) {
        errno = EINVAL;

        return -1;
    }

    long rc = __astia_fio_unlinkat(dirfd, path, (flags & 0x200) != 0);

    return rc < 0 ? fail(rc) : 0;
}

int rmdir(const char* path) {
    if (path == NULL) {
        errno = EFAULT;

        return -1;
    }

    long rc = __astia_fio_unlink(path, 1);

    return rc < 0 ? fail(rc) : 0;
}
