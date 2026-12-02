#include <errno.h>
#include <mntent.h>
#include <stdlib.h>
#include <string.h>

/*
 * astia libc — mount-table parsing.
 *
 * The kernel's /proc/mounts is the only mount database: setmntent() opens it
 * as a normal stream and getmntent() splits each line into the six fields,
 * decoding the octal escapes the kernel uses for whitespace and backslash.
 */

enum { MNTENT_STREAMS = 4, MNTENT_LINE = 4096 };

struct mntent_stream {
    FILE*         stream;
    struct mntent entry;
    char          buffer[MNTENT_LINE];
};

static struct mntent_stream streams[MNTENT_STREAMS];

static struct mntent_stream* stream_for(FILE* stream, int create) {
    struct mntent_stream* free_slot = NULL;

    for (size_t i = 0; i < MNTENT_STREAMS; ++i) {
        if (streams[i].stream == stream)
            return &streams[i];

        if (streams[i].stream == NULL && free_slot == NULL)
            free_slot = &streams[i];
    }

    if (!create || free_slot == NULL)
        return NULL;

    free_slot->stream = stream;

    return free_slot;
}

static int decode_escape(const char* cursor, char* out) {
    if (cursor[0] != '\\' || cursor[1] < '0' || cursor[1] > '3' || cursor[2] < '0' ||
        cursor[2] > '7' || cursor[3] < '0' || cursor[3] > '7')
        return 0;

    *out =
        (char) (((cursor[1] - '0') << 6) | ((cursor[2] - '0') << 3) | (cursor[3] - '0'));

    return 4;
}

static void unescape(char* text) {
    char* write = text;

    for (char* read = text; *read != '\0';) {
        char decoded;
        int  consumed = decode_escape(read, &decoded);

        if (consumed != 0) {
            *write++ = decoded;
            read += consumed;
        }
        else {
            *write++ = *read++;
        }
    }

    *write = '\0';
}

/* Splits one mount entry into fields, unescaping each.  Returns 0 when the
 * line does not describe a mount (blank or comment) and 1 otherwise. */
static int parse(char* line, struct mntent* entry) {
    char* fields[6];

    int count = 0;

    char* cursor = line;

    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }

    if (*cursor == '\0' || *cursor == '\n' || *cursor == '#')
        return 0;

    for (;;) {
        if (count == 6)
            return 0;

        fields[count++] = cursor;

        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n') {
            ++cursor;
        }

        if (*cursor == '\0' || *cursor == '\n') {
            *cursor = '\0';

            break;
        }

        *cursor++ = '\0';

        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }
    }

    if (count < 4)
        return 0;

    entry->mnt_fsname = fields[0];
    entry->mnt_dir    = fields[1];
    entry->mnt_type   = fields[2];
    entry->mnt_opts   = fields[3];
    entry->mnt_freq   = count > 4 ? atoi(fields[4]) : 0;
    entry->mnt_passno = count > 5 ? atoi(fields[5]) : 0;

    for (int i = 0; i < count; ++i) {
        unescape(fields[i]);
    }

    return 1;
}

FILE* setmntent(const char* file, const char* mode) {
    FILE* stream = fopen(file, mode);
    if (stream != NULL)
        (void) stream_for(stream, 1);

    return stream;
}

struct mntent* getmntent_r(FILE* stream, struct mntent* result, char* buffer,
                           int buffer_size) {
    if (stream == NULL || result == NULL || buffer == NULL || buffer_size <= 0) {
        errno = EINVAL;

        return NULL;
    }

    while (fgets(buffer, buffer_size, stream) != NULL) {
        if (parse(buffer, result))
            return result;
    }

    return NULL;
}

struct mntent* getmntent(FILE* stream) {
    struct mntent_stream* slot = stream_for(stream, 1);
    if (slot == NULL) {
        errno = EMFILE;

        return NULL;
    }

    return getmntent_r(stream, &slot->entry, slot->buffer, (int) sizeof slot->buffer);
}

int endmntent(FILE* stream) {
    struct mntent_stream* slot = stream_for(stream, 0);
    if (slot != NULL)
        slot->stream = NULL;

    if (stream != NULL)
        (void) fclose(stream);

    return 1;
}

int addmntent(FILE* stream, const struct mntent* entry) {
    (void) stream;
    (void) entry;

    /* The mount table is kernel-owned: user-space cannot append to it. */
    errno = EROFS;

    return 1;
}

char* hasmntopt(const struct mntent* entry, const char* option) {
    if (entry == NULL || entry->mnt_opts == NULL || option == NULL)
        return NULL;

    size_t length = strlen(option);

    char* cursor = entry->mnt_opts;

    while (*cursor != '\0') {
        if (strncmp(cursor, option, length) == 0 &&
            (cursor[length] == '\0' || cursor[length] == ','))
            return cursor;

        while (*cursor != '\0' && *cursor != ',') {
            ++cursor;
        }

        if (*cursor == ',')
            ++cursor;
    }

    return NULL;
}
