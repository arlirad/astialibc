#include <stdio_ext.h>
#include <sys/resource.h>
#include <sys/wait.h>

#include <alloca.h>
#include <err.h>
#include <errno.h>
#include <getopt.h>
#include <langinfo.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

static int fails;

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            fails++;                                               \
        }                                                          \
    } while (0)

static void check_stpcpy(void) {
    char buffer[16];

    memset(buffer, 0x7f, sizeof buffer);

    char* end = stpcpy(buffer, "abc");

    CHECK(strcmp(buffer, "abc") == 0);
    CHECK(end == buffer + 3);

    end = stpncpy(buffer, "abcdef", 4);

    CHECK(memcmp(buffer, "abcd", 4) == 0);
    CHECK(end == buffer + 4);

    memset(buffer, 0x7f, sizeof buffer);

    end = stpncpy(buffer, "ab", 5);

    CHECK(strcmp(buffer, "ab") == 0);
    CHECK(end == buffer + 2);
    CHECK(buffer[2] == '\0' && buffer[3] == '\0' && buffer[4] == '\0');
}

static void check_strsignal(void) {
    CHECK(strsignal(SIGINT) != NULL);
    CHECK(strsignal(SIGTERM) != NULL);
    CHECK(strsignal(SIGINT) != strsignal(SIGTERM));
    CHECK(strsignal(12345) != NULL);
}

static void check_random(void) {
    srandom(42);

    const long first  = random();
    const long second = random();

    CHECK(first >= 0);
    CHECK(first != second);

    srandom(42);
    CHECK(random() == first);
    CHECK(random() == second);

    srandom(7);
    CHECK(random() != first);
}

static void check_langinfo(void) {
    CHECK(nl_langinfo(CODESET) != NULL);
    CHECK(nl_langinfo(CODESET)[0] != '\0');
    CHECK(strcmp(nl_langinfo(RADIXCHAR), ".") == 0);
    CHECK(nl_langinfo(THOUSEP) != NULL);
}

static void check_getopt_reset(void) {
    char* args[] = {(char*) "tool", (char*) "-a", (char*) "-b", NULL};

    int argc = 3;
    int seen = 0;

    optind = 1;

    int option;

    while ((option = getopt(argc, args, "ab")) != -1) {
        seen |= option == 'a' ? 1 : option == 'b' ? 2 : 0;
    }

    CHECK(seen == 3);

    optreset = 1;
    seen     = 0;

    while ((option = getopt(argc, args, "ab")) != -1) {
        seen |= option == 'a' ? 1 : option == 'b' ? 2 : 0;
    }

    CHECK(seen == 3);
}

static void check_optind_zero(void) {
    static const struct option options[] = {
        {"version", no_argument, NULL, 'v'},
        {NULL, 0, NULL, 0},
    };
    char* args[] = {(char*) "tool", (char*) "--version", NULL};

    optind = 0;

    CHECK(getopt_long(2, args, "v", options, NULL) == 'v');
    CHECK(getopt_long(2, args, "v", options, NULL) == -1);

    char* shorts[] = {(char*) "tool", (char*) "-v", NULL};

    optind = 0;

    CHECK(getopt(2, shorts, "v") == 'v');
    CHECK(getopt(2, shorts, "v") == -1);
}

static void check_alloca(void) {
    char* memory = alloca(32);

    CHECK(memory != NULL);

    strcpy(memory, "stack");
    CHECK(strcmp(memory, "stack") == 0);
}

static void check_putwc(void) {
    const char* path = "/tmp/astia-posix-gaps";
    FILE*       file = fopen(path, "w");

    CHECK(file != NULL);

    CHECK(putwc(L'A', file) != WEOF);
    CHECK(putwc(L'B', file) != WEOF);
    CHECK(fclose(file) == 0);

    file = fopen(path, "r");

    CHECK(file != NULL);

    char bytes[8] = {0};

    CHECK(fread(bytes, 1, sizeof bytes - 1, file) == 2);
    CHECK(bytes[0] == 'A' && bytes[1] == 'B');

    fclose(file);
    remove(path);
}

static void check_fpending(void) {
    const char* path = "/tmp/astia-posix-fpending";
    FILE*       file = fopen(path, "w");

    CHECK(file != NULL);

    CHECK(fputs("abc", file) >= 0);
    CHECK(__fpending(file) == 3);

    CHECK(fflush(file) == 0);
    CHECK(__fpending(file) == 0);

    fclose(file);
    remove(path);
}

static void check_fork_family(void) {
    const pid_t child = vfork();

    CHECK(child >= 0);

    if (child == 0)
        _exit(7);

    int status = 0;

    CHECK(waitpid(child, &status, 0) == child);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 7);

    const pid_t second = fork();

    CHECK(second >= 0);

    if (second == 0)
        _exit(3);

    struct rusage usage;

    memset(&usage, 0xa5, sizeof usage);

    int third_status = 0;

    pid_t reaped = 0;

    do {
        reaped = wait3(&third_status, 0, &usage);
    } while (reaped < 0 && errno == EINTR);

    CHECK(reaped == second);
    CHECK(WIFEXITED(third_status) && WEXITSTATUS(third_status) == 3);
    CHECK(usage.ru_utime.tv_sec == 0 && usage.ru_utime.tv_usec == 0);
    CHECK(usage.ru_maxrss == 0);
}

static void check_timing_and_priority(void) {
    CHECK(usleep(1000) == 0);

    CHECK(setpriority(PRIO_PROCESS, 0, 5) == -1);
    CHECK(errno == ENOSYS);
    CHECK(getpriority(PRIO_PROCESS, 0) == -1);
    CHECK(errno == ENOSYS);
}

static void check_err_family(void) {
    const int saved = dup(2);
    int       fds[2];

    CHECK(saved >= 0);
    CHECK(pipe(fds) == 0);
    CHECK(dup2(fds[1], 2) == 2);
    CHECK(close(fds[1]) == 0);

    warnx("warn %d", 7);
    fflush(stderr);

    CHECK(dup2(saved, 2) == 2);
    CHECK(close(saved) == 0);

    char buffer[64] = {0};

    CHECK(read(fds[0], buffer, sizeof buffer - 1) > 0);
    CHECK(strstr(buffer, "warn 7") != NULL);
    CHECK(close(fds[0]) == 0);

    const pid_t child = fork();
    if (child == 0)
        errx(7, "leaving");

    int status = 0;

    CHECK(child > 0);
    CHECK(waitpid(child, &status, 0) == child);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 7);
}

int main(void) {
    check_stpcpy();
    check_strsignal();
    check_random();
    check_langinfo();
    check_getopt_reset();
    check_optind_zero();
    check_alloca();
    check_putwc();
    check_fpending();
    check_fork_family();
    check_err_family();
    check_timing_and_priority();

    if (fails != 0) {
        printf("posix gaps: %d failure(s)\n", fails);

        return 1;
    }

    puts("posix gaps: ok");

    return 0;
}
