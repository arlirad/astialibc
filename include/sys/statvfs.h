#pragma once

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Filesystem statistics, enough for the portable tools that report free
   space.  Astia has no per-filesystem block accounting yet, so the values
   describe a large synthetic volume; the call still fails with the path's
   own error so a missing file is reported honestly. */
struct statvfs {
    unsigned long f_bsize;   /* filesystem block size */
    unsigned long f_frsize;  /* fragment size */
    fsblkcnt_t    f_blocks;  /* size of fs in f_frsize units */
    fsblkcnt_t    f_bfree;   /* free blocks */
    fsblkcnt_t    f_bavail;  /* free blocks for unprivileged users */
    fsfilcnt_t    f_files;   /* inodes */
    fsfilcnt_t    f_ffree;   /* free inodes */
    fsfilcnt_t    f_favail;  /* free inodes for unprivileged users */
    unsigned long f_fsid;    /* filesystem id */
    unsigned long f_flag;    /* mount flags */
    unsigned long f_namemax; /* maximum filename length */
};

int statvfs(const char* path, struct statvfs* buffer);
int fstatvfs(int fd, struct statvfs* buffer);

#ifdef __cplusplus
}
#endif
