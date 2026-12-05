#define _POSIX_C_SOURCE 200809L

/*
 * POSIX regex: compilation, matching, captures, flags and error reporting
 * through the TRE engine.
 */

#include <regex.h>
#include <stdio.h>
#include <string.h>

static int fails;

#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            fails++;                                                        \
        }                                                                   \
    } while (0)

static int matches(const char* pattern, int flags, const char* text) {
    regex_t regex;

    int result = regcomp(&regex, pattern, flags);

    if (result != 0) {
        char message[128];

        regerror(result, &regex, message, sizeof message);
        fprintf(stderr, "FAIL regcomp(%s): %s\n", pattern, message);

        fails++;

        return -1;
    }

    result = regexec(&regex, text, 0, NULL, 0);

    regfree(&regex);

    return result;
}

static void test_literal_and_offsets(void) {
    regex_t    regex;
    regmatch_t match;

    CHECK(regcomp(&regex, "world", 0) == 0);
    CHECK(regexec(&regex, "hello world", 1, &match, 0) == 0);
    CHECK(match.rm_so == 6);
    CHECK(match.rm_eo == 11);
    regfree(&regex);

    CHECK(matches("^hello$", 0, "hello") == 0);
    CHECK(matches("^hello$", 0, "hello!") == REG_NOMATCH);
}

static void test_groups_and_alternation(void) {
    regex_t    regex;
    regmatch_t match[3];

    CHECK(regcomp(&regex, "(ab)(c+)", REG_EXTENDED) == 0);
    CHECK(regexec(&regex, "xxabccc", 3, match, 0) == 0);
    CHECK(match[0].rm_so == 2 && match[0].rm_eo == 7);
    CHECK(match[1].rm_so == 2 && match[1].rm_eo == 4);
    CHECK(match[2].rm_so == 4 && match[2].rm_eo == 7);
    regfree(&regex);

    CHECK(matches("cat|dog", REG_EXTENDED, "hotdog") == 0);
    CHECK(matches("cat|dog", REG_EXTENDED, "bird") == REG_NOMATCH);
    CHECK(matches("a{2,3}", REG_EXTENDED, "aa") == 0);
    CHECK(matches("a{2,3}", REG_EXTENDED, "a") == REG_NOMATCH);
}

static void test_classes_and_icase(void) {
    CHECK(matches("[[:digit:]]+", REG_EXTENDED, "abc123") == 0);
    CHECK(matches("[[:digit:]]+", REG_EXTENDED, "abc") == REG_NOMATCH);
    CHECK(matches("[a-z]+", REG_EXTENDED, "ABCdef") == 0);
    CHECK(matches("[a-z]+", REG_EXTENDED, "ABC") == REG_NOMATCH);
    CHECK(matches("hello", REG_ICASE, "HeLLo") == 0);
    CHECK(matches("hello", 0, "HeLLo") == REG_NOMATCH);
}

static void test_newline_and_assertions(void) {
    CHECK(matches("a.b", REG_EXTENDED, "a\nb") == 0);
    CHECK(matches("a.b", REG_EXTENDED | REG_NEWLINE, "a\nb") == REG_NOMATCH);
    CHECK(matches("^b", REG_EXTENDED, "a\nb") == REG_NOMATCH);
    CHECK(matches("^b", REG_EXTENDED | REG_NEWLINE, "a\nb") == 0);
    CHECK(matches("b$", REG_EXTENDED, "b\n") == REG_NOMATCH);

    regex_t regex;

    CHECK(regcomp(&regex, "abc", 0) == 0);
    CHECK(regexec(&regex, "abc", 0, NULL, REG_NOTBOL) == 0);
    CHECK(regexec(&regex, "xabc", 0, NULL, 0) == 0);
    regfree(&regex);
}

static void test_backreference(void) {
    /* Back references are a BRE feature; in ERE they are undefined. */
    CHECK(matches("\\(a\\)\\1", 0, "aa") == 0);
    CHECK(matches("\\(a\\)\\1", 0, "ab") == REG_NOMATCH);
}

static void test_errors(void) {
    regex_t regex;

    char message[128];
    int  result = regcomp(&regex, "(", REG_EXTENDED);

    CHECK(result != 0);
    CHECK(regerror(result, &regex, message, sizeof message) > 0);
    CHECK(strlen(message) > 0);

    result = regcomp(&regex, "[z-a]", REG_EXTENDED);

    CHECK(result == REG_ERANGE);
}

int main(void) {
    test_literal_and_offsets();
    test_groups_and_alternation();
    test_classes_and_icase();
    test_newline_and_assertions();
    test_backreference();
    test_errors();

    return fails == 0 ? 0 : 1;
}
