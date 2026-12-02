#include <glob.h>

#include <stdio.h>
#include <stdlib.h>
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

static void make_file(const char* directory, const char* name) {
    char  path[512];
    FILE* file;

    snprintf(path, sizeof path, "%s/%s", directory, name);
    file = fopen(path, "w");

    CHECK(file != NULL);

    if (file != NULL) {
        fputs("x", file);
        fclose(file);
    }
}

static void make_directory(const char* directory, const char* name) {
    char path[512];

    snprintf(path, sizeof path, "%s/%s", directory, name);
    CHECK(mkdir(path, 0755) == 0);
}

static void remove_file(const char* directory, const char* name) {
    char path[512];

    snprintf(path, sizeof path, "%s/%s", directory, name);
    CHECK(unlink(path) == 0);
}

static void remove_directory(const char* directory, const char* name) {
    char path[512];

    snprintf(path, sizeof path, "%s/%s", directory, name);
    CHECK(rmdir(path) == 0);
}

static void expect_slot(const glob_t* matches, size_t slot, const char* directory,
                        const char* name) {
    char expected[512];

    snprintf(expected, sizeof expected, "%s/%s", directory, name);

    CHECK(matches->gl_pathv[slot] != NULL);

    if (matches->gl_pathv[slot] != NULL)
        CHECK(strcmp(matches->gl_pathv[slot], expected) == 0);
}

static void expect_path(const glob_t* matches, size_t index, const char* directory,
                        const char* name) {
    CHECK(index < matches->gl_pathc);

    if (index < matches->gl_pathc)
        expect_slot(matches, index, directory, name);
}

int main(void) {
    char   root[] = "/tmp/astia-glob-XXXXXX";
    char   pattern[512];
    glob_t matches;

    CHECK(mkdtemp(root) != NULL);

    make_file(root, "a.c");
    make_file(root, "b.c");
    make_file(root, "alpha.c");
    make_file(root, "beta.c");
    make_file(root, "notes.txt");
    make_file(root, ".hidden");
    make_directory(root, "sub");

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*", root);

    CHECK(glob(pattern, 0, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 6);
    CHECK(matches.gl_pathv[6] == NULL);
    expect_path(&matches, 0, root, "a.c");
    expect_path(&matches, 1, root, "alpha.c");
    expect_path(&matches, 2, root, "b.c");
    expect_path(&matches, 3, root, "beta.c");
    expect_path(&matches, 4, root, "notes.txt");
    expect_path(&matches, 5, root, "sub");
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*.c", root);

    CHECK(glob(pattern, 0, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 4);
    expect_path(&matches, 0, root, "a.c");
    expect_path(&matches, 1, root, "alpha.c");
    expect_path(&matches, 2, root, "b.c");
    expect_path(&matches, 3, root, "beta.c");
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/?.c", root);

    CHECK(glob(pattern, 0, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 2);
    expect_path(&matches, 0, root, "a.c");
    expect_path(&matches, 1, root, "b.c");
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/[ab].c", root);

    CHECK(glob(pattern, 0, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 2);
    expect_path(&matches, 0, root, "a.c");
    expect_path(&matches, 1, root, "b.c");
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*.rs", root);

    CHECK(glob(pattern, 0, NULL, &matches) == GLOB_NOMATCH);
    CHECK(matches.gl_pathc == 0);
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*.rs", root);

    CHECK(glob(pattern, GLOB_NOCHECK, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 1);
    CHECK(matches.gl_pathv[0] != NULL);

    if (matches.gl_pathv[0] != NULL)
        CHECK(strcmp(matches.gl_pathv[0], pattern) == 0);

    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*", root);

    CHECK(glob(pattern, GLOB_MARK, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 6);

    {
        char directory_mark[512];

        snprintf(directory_mark, sizeof directory_mark, "%s/sub/", root);
        CHECK(matches.gl_pathv[5] != NULL);

        if (matches.gl_pathv[5] != NULL)
            CHECK(strcmp(matches.gl_pathv[5], directory_mark) == 0);
    }

    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    matches.gl_offs = 2;
    snprintf(pattern, sizeof pattern, "%s/*.c", root);

    CHECK(glob(pattern, GLOB_DOOFFS, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 4);
    CHECK(matches.gl_offs == 2);
    CHECK(matches.gl_pathv[0] == NULL);
    CHECK(matches.gl_pathv[1] == NULL);
    expect_slot(&matches, 2, root, "a.c");
    expect_slot(&matches, 3, root, "alpha.c");
    expect_slot(&matches, 4, root, "b.c");
    expect_slot(&matches, 5, root, "beta.c");
    CHECK(matches.gl_pathv[6] == NULL);
    globfree(&matches);

    memset(&matches, 0, sizeof matches);
    snprintf(pattern, sizeof pattern, "%s/*.c", root);

    CHECK(glob(pattern, 0, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 4);
    snprintf(pattern, sizeof pattern, "%s/*.txt", root);

    CHECK(glob(pattern, GLOB_APPEND, NULL, &matches) == 0);
    CHECK(matches.gl_pathc == 5);
    expect_path(&matches, 4, root, "notes.txt");
    CHECK(matches.gl_pathv[5] == NULL);
    globfree(&matches);

    remove_file(root, "a.c");
    remove_file(root, "b.c");
    remove_file(root, "alpha.c");
    remove_file(root, "beta.c");
    remove_file(root, "notes.txt");
    remove_file(root, ".hidden");
    remove_directory(root, "sub");
    CHECK(rmdir(root) == 0);

    if (failures != 0) {
        printf("%d failure(s)\n", failures);

        return 1;
    }

    puts("glob_test: ok");

    return 0;
}
