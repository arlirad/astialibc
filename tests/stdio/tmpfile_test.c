#define _POSIX_C_SOURCE 200809L

/*
 * POSIX temporaries and the unlocked stdio aliases: tmpfile() must return a
 * seekable, unlinked stream; tmpnam() must not create anything; the
 * unlocked calls must behave like their locked counterparts while streams
 * have no lock to take.
 */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails;

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            fails++;                                               \
        }                                                          \
    } while (0)

static void test_tmpfile_roundtrip(void) {
    FILE* stream = tmpfile();

    CHECK(stream != NULL);

    if (stream == NULL)
        return;

    CHECK(fileno(stream) >= 0);
    CHECK(fwrite("hello", 1, 5, stream) == 5);
    CHECK(ftell(stream) == 5);
    CHECK(fseek(stream, 0, SEEK_SET) == 0);

    char buffer[8] = {0};

    CHECK(fread(buffer, 1, 5, stream) == 5);
    CHECK(strcmp(buffer, "hello") == 0);
    CHECK(fclose(stream) == 0);
}

static void test_tmpnam(void) {
    char path[L_tmpnam];

    char* name = tmpnam(path);

    CHECK(name == path);
    CHECK(strncmp(path, P_tmpdir "/", sizeof(P_tmpdir)) == 0);
    CHECK(access(path, F_OK) != 0);
    CHECK(tmpnam(NULL) != NULL);
}

static void test_unlocked_stdio(void) {
    FILE* stream = tmpfile();

    CHECK(stream != NULL);

    if (stream == NULL)
        return;

    flockfile(stream);
    CHECK(ftrylockfile(stream) == 0);

    CHECK(putc_unlocked('a', stream) == 'a');
    CHECK(putc_unlocked('b', stream) == 'b');
    CHECK(putc_unlocked('c', stream) == 'c');
    funlockfile(stream);

    CHECK(fseek(stream, 0, SEEK_SET) == 0);
    CHECK(getc_unlocked(stream) == 'a');
    CHECK(getc_unlocked(stream) == 'b');
    CHECK(getc_unlocked(stream) == 'c');
    CHECK(fclose(stream) == 0);
}

static void test_setjmp_aliases(void) {
    jmp_buf environment;

    volatile int value = 0;

    if (_setjmp(environment) == 0) {
        value = 1;

        _longjmp(environment, 42);
    }
    else {
        value = 2;
    }

    CHECK(value == 2);
}

static void test_getline(void) {
    FILE* stream = tmpfile();

    CHECK(stream != NULL);

    if (stream == NULL)
        return;

    CHECK(fputs("alpha\nbeta\nlonger line\n", stream) >= 0);
    rewind(stream);

    char*  line = NULL;
    size_t cap  = 0;

    CHECK(getline(&line, &cap, stream) == 6);
    CHECK(line != NULL && strcmp(line, "alpha\n") == 0);

    CHECK(getline(&line, &cap, stream) == 5);
    CHECK(line != NULL && strcmp(line, "beta\n") == 0);

    CHECK(getdelim(&line, &cap, '\n', stream) == 12);
    CHECK(line != NULL && strcmp(line, "longer line\n") == 0);

    CHECK(getline(&line, &cap, stream) == -1); /* EOF, nothing read */

    free(line);
    fclose(stream);
}

int main(void) {
    test_tmpfile_roundtrip();
    test_getline();
    test_tmpnam();
    test_unlocked_stdio();
    test_setjmp_aliases();

    return fails == 0 ? 0 : 1;
}
