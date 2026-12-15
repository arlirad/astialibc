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

/* f_flag bits, glibc numbering.  Astia reports no mount flags yet, so
   the values are for classifying what a filesystem hands back. */
#define ST_RDONLY 1
#define ST_NOSUID 2
#define ST_NODEV 4
#define ST_NOEXEC 8
#define ST_SYNCHRONOUS 16
#define ST_MANDLOCK 64
#define ST_WRITE 128
#define ST_APPEND 256
#define ST_IMMUTABLE 512
#define ST_NOATIME 1024
#define ST_NODIRATIME 2048
#define ST_RELATIME 4096

#ifdef __cplusplus
}
#endif
