#pragma once

/*
 * astia libc — <mntent.h>
 *
 * The traditional mount-table interface, reading the kernel's /proc/mounts
 * (or whatever stream the caller opens).  Fields are unescaped in place:
 * the kernel encodes space, tab, newline and backslash as \040, \011, \012
 * and \134.
 */

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define _PATH_MOUNTED  "/proc/mounts"
#define _PATH_MNTTAB   "/etc/fstab"
#define _PATH_MNTTAB2  "/etc/mtab"

#define MOUNTED  _PATH_MOUNTED
#define MNTTAB   _PATH_MNTTAB
#define MNTTAB2  _PATH_MNTTAB2

struct mntent {
    char* mnt_fsname;
    char* mnt_dir;
    char* mnt_type;
    char* mnt_opts;
    int   mnt_freq;
    int   mnt_passno;
};

FILE*            setmntent(const char* file, const char* mode);
struct mntent*   getmntent(FILE* stream);
struct mntent*   getmntent_r(FILE* stream, struct mntent* result, char* buffer,
                             int buffer_size);
int              endmntent(FILE* stream);
int              addmntent(FILE* stream, const struct mntent* entry);
char*            hasmntopt(const struct mntent* entry, const char* option);

#ifdef __cplusplus
}
#endif
