#include <mntent.h>

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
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
    char path[] = "/tmp/astia-mntent-XXXXXX";
    int  fd     = mkstemp(path);

    CHECK(fd >= 0);

    FILE* table = fdopen(fd, "w+");

    CHECK(table != NULL);

    fputs("# a comment\n"
          "\n"
          "/dev/sda1 / ext2 rw,relatime 0 0\n"
          "proc /proc proc rw,nosuid 0 0\n"
          "/dev/my\\040disk /mnt/space\\040dir ext4 ro 0 0\n",
          table);
    fflush(table);
    rewind(table);

    struct mntent* entry = getmntent(table);

    CHECK(entry != NULL);
    CHECK(strcmp(entry->mnt_fsname, "/dev/sda1") == 0);
    CHECK(strcmp(entry->mnt_dir, "/") == 0);
    CHECK(strcmp(entry->mnt_type, "ext2") == 0);
    CHECK(strcmp(entry->mnt_opts, "rw,relatime") == 0);
    CHECK(entry->mnt_freq == 0);
    CHECK(entry->mnt_passno == 0);

    entry = getmntent(table);

    CHECK(entry != NULL);
    CHECK(strcmp(entry->mnt_type, "proc") == 0);
    CHECK(hasmntopt(entry, "nosuid") != NULL);
    CHECK(hasmntopt(entry, "nosui") == NULL);

    entry = getmntent(table);

    CHECK(entry != NULL);
    CHECK(strcmp(entry->mnt_fsname, "/dev/my disk") == 0);
    CHECK(strcmp(entry->mnt_dir, "/mnt/space dir") == 0);
    CHECK(strcmp(entry->mnt_opts, "ro") == 0);

    CHECK(getmntent(table) == NULL);

    CHECK(endmntent(table) == 1);
    unlink(path);

    if (failures != 0) {
        printf("%d failure(s)\n", failures);

        return 1;
    }

    puts("mntent_test: ok");

    return 0;
}
