#include <getopt.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static void test_long_options(void) {
    char* argv[] = {
        (char*) "prog",
        (char*) "--alpha",
        (char*) "--beta=value",
        (char*) "--gamma",
        (char*) "--",
        (char*) "rest",
        NULL,
    };
    struct option options[] = {
        {"alpha", no_argument, NULL, 'a'},
        {"beta", required_argument, NULL, 'b'},
        {"gamma", no_argument, NULL, 'g'},
        {NULL, 0, NULL, 0},
    };

    int index = -1;

    optind = 1;
    opterr = 0;

    CHECK(getopt_long(6, argv, "ab:g", options, &index) == 'a');
    CHECK(optind == 2);

    CHECK(getopt_long(6, argv, "ab:g", options, &index) == 'b');
    CHECK(optarg != NULL && strcmp(optarg, "value") == 0);
    CHECK(index == 1);
    CHECK(optind == 3);

    CHECK(getopt_long(6, argv, "ab:g", options, &index) == 'g');
    CHECK(optind == 4);

    CHECK(getopt_long(6, argv, "ab:g", options, &index) == -1);
    CHECK(optind == 5);
}

static void test_flag(void) {
    char*         argv[]    = {(char*) "prog", (char*) "--flag", NULL};
    struct option options[] = {
        {"flag", no_argument, NULL, 0},
        {NULL, 0, NULL, 0},
    };

    int flag = 0;

    options[0].flag = &flag;
    options[0].val  = 7;

    optind = 1;
    opterr = 0;

    CHECK(getopt_long(2, argv, "", options, NULL) == 0);
    CHECK(flag == 7);
    CHECK(optind == 2);
}

static void test_abbreviation(void) {
    char*         argv[]    = {(char*) "prog", (char*) "--bet=z", NULL};
    struct option options[] = {
        {"beta", required_argument, NULL, 'b'},
        {NULL, 0, NULL, 0},
    };

    optind = 1;
    opterr = 0;

    CHECK(getopt_long(2, argv, "b:", options, NULL) == 'b');
    CHECK(optarg != NULL && strcmp(optarg, "z") == 0);
    CHECK(optind == 2);
}

static void test_missing_argument(void) {
    char*         argv[]    = {(char*) "prog", (char*) "--beta", NULL};
    struct option options[] = {
        {"beta", required_argument, NULL, 'b'},
        {NULL, 0, NULL, 0},
    };

    optind = 1;
    opterr = 0;

    CHECK(getopt_long(2, argv, "b:", options, NULL) == '?');
    CHECK(optopt == 'b');
    CHECK(optind == 2);
}

int main(void) {
    test_long_options();
    test_flag();
    test_abbreviation();
    test_missing_argument();

    if (failures != 0) {
        printf("%d failure(s)\n", failures);

        return 1;
    }

    puts("getopt_long_test: ok");

    return 0;
}
