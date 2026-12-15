#include "internal/file_port.h"
#include <sys/stat.h>

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* One batched ring operation fills this many entries; readdir() serves them
   from memory instead of paying a full AIO transaction per entry. */
#define ASTIA_DIR_BATCH_ENTRIES 32

struct astia_dir {
    int           fd;
    unsigned long index;
    struct dirent entry;
    astia_dirent  batch[ASTIA_DIR_BATCH_ENTRIES];
    unsigned int  batch_count;
    unsigned int  batch_index;
};

DIR* opendir(const char* path) {
    struct astia_dir* directory;

    long fd;

    if (path == 0) {
        errno = EINVAL;

        return 0;
    }

    fd = __astia_fio_open(path, FIO_READ | FIO_DIRECTORY, 0);
    if (fd < 0) {
        errno = (int) -fd;

        return 0;
    }

    directory = malloc(sizeof *directory);
    if (directory == 0) {
        (void) __astia_fio_close((int) fd);

        errno = ENOMEM;

        return 0;
    }

    directory->fd          = (int) fd;
    directory->index       = 0;
    directory->batch_count = 0;
    directory->batch_index = 0;

    return directory;
}

DIR* fdopendir(int fd) {
    struct astia_dir* directory;
    struct stat       status;

    if (fstat(fd, &status) < 0)
        return 0;

    if (!S_ISDIR(status.st_mode)) {
        errno = ENOTDIR;

        return 0;
    }

    directory = malloc(sizeof *directory);
    if (directory == 0) {
        errno = ENOMEM;

        return 0;
    }

    directory->fd          = fd;
    directory->index       = 0;
    directory->batch_count = 0;
    directory->batch_index = 0;

    return (DIR*) directory;
}

int dirfd(DIR* handle) {
    struct astia_dir* directory = (struct astia_dir*) handle;
    if (directory == NULL) {
        errno = EINVAL;

        return -1;
    }

    return directory->fd;
}

struct dirent* readdir(DIR* handle) {
    struct astia_dir* directory = (struct astia_dir*) handle;
    astia_dirent*     result;

    long rc;

    if (directory == 0) {
        errno = EBADF;

        return 0;
    }

    if (directory->batch_index >= directory->batch_count) {
        rc = __astia_fio_readdir_batch(directory->fd, directory->index, directory->batch,
                                       ASTIA_DIR_BATCH_ENTRIES);
        if (rc == 0)
            return 0;

        if (rc < 0) {
            errno = (int) -rc;

            return 0;
        }

        directory->index += (unsigned long) rc;
        directory->batch_count = (unsigned int) rc;
        directory->batch_index = 0;
    }

    result = &directory->batch[directory->batch_index++];

    directory->entry.d_ino    = (unsigned long) result->ino;
    directory->entry.d_type   = (unsigned char) result->type;
    directory->entry.d_reclen = (unsigned short) (result->namelen + 1);

    memcpy(directory->entry.d_name, result->name, result->namelen);

    directory->entry.d_name[result->namelen] = '\0';

    return &directory->entry;
}

int closedir(DIR* handle) {
    struct astia_dir* directory = (struct astia_dir*) handle;

    long rc;

    if (directory == 0) {
        errno = EBADF;

        return -1;
    }

    rc = __astia_fio_close(directory->fd);

    free(directory);

    if (rc < 0) {
        errno = (int) -rc;

        return -1;
    }

    return 0;
}

void rewinddir(DIR* handle) {
    struct astia_dir* directory = (struct astia_dir*) handle;
    if (directory != 0) {
        directory->index       = 0;
        directory->batch_count = 0;
        directory->batch_index = 0;
    }
}

int alphasort(const struct dirent** left, const struct dirent** right) {
    return strcoll((*left)->d_name, (*right)->d_name);
}

/* qsort() takes a different comparator type than scandir's caller; sorting
   the (small) directory by hand keeps the caller's comparison exact. */
static int compare_entries(int (*compare)(const struct dirent**, const struct dirent**),
                           struct dirent* left, struct dirent* right) {
    const struct dirent* left_entry  = left;
    const struct dirent* right_entry = right;

    return compare(&left_entry, &right_entry);
}

int scandir(const char* path, struct dirent*** namelist,
            int (*filter)(const struct dirent*),
            int (*compare)(const struct dirent**, const struct dirent**)) {
    if (path == NULL || namelist == NULL) {
        errno = EINVAL;

        return -1;
    }

    DIR* directory = opendir(path);
    if (directory == NULL)
        return -1;

    size_t count    = 0;
    size_t capacity = 16;

    struct dirent** list = malloc(capacity * sizeof *list);

    if (list == NULL) {
        closedir(directory);

        errno = ENOMEM;

        return -1;
    }

    struct dirent* entry;

    while ((entry = readdir(directory)) != NULL) {
        if (filter != NULL && !filter(entry))
            continue;

        if (count == capacity) {
            size_t grown_capacity = capacity * 2;

            struct dirent** grown = realloc(list, grown_capacity * sizeof *grown);

            if (grown == NULL)
                goto fail;

            list     = grown;
            capacity = grown_capacity;
        }

        struct dirent* copy = malloc(sizeof *copy);
        if (copy == NULL)
            goto fail;

        *copy       = *entry;
        list[count] = copy;

        ++count;
    }

    closedir(directory);

    if (compare != NULL) {
        for (size_t i = 1; i < count; ++i) {
            struct dirent* value = list[i];

            size_t j = i;

            while (j > 0 && compare_entries(compare, list[j - 1], value) > 0) {
                list[j] = list[j - 1];

                --j;
            }

            list[j] = value;
        }
    }

    *namelist = list;

    return (int) count;

fail:
    closedir(directory);

    for (size_t i = 0; i < count; ++i) {
        free(list[i]);
    }

    free(list);

    errno = ENOMEM;

    return -1;
}
