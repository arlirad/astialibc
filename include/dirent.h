#pragma once

#include <sys/types.h>

typedef struct astia_dir DIR;

struct dirent {
    unsigned long  d_ino;
    unsigned short d_reclen;
    unsigned char  d_type;
    char           d_name[256];
};

#define DT_UNKNOWN 0
#define DT_FIFO 1
#define DT_CHR 2
#define DT_DIR 4
#define DT_BLK 6
#define DT_REG 8
#define DT_LNK 10
#define DT_SOCK 12

#ifdef __cplusplus
extern "C" {
#endif

DIR*           opendir(const char* path);
DIR*           fdopendir(int fd);
struct dirent* readdir(DIR* directory);
int            closedir(DIR* directory);
int            dirfd(DIR* directory);
void           rewinddir(DIR* directory);
int            scandir(const char* path, struct dirent*** namelist,
                       int (*filter)(const struct dirent*),
                       int (*compare)(const struct dirent**, const struct dirent**));
int            alphasort(const struct dirent** left, const struct dirent** right);

#ifdef __cplusplus
}
#endif
