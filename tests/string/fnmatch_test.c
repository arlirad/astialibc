#include <fnmatch.h>

#include <stdio.h>

static int failures;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main(void) {
    CHECK(fnmatch("abc", "abc", 0) == 0);
    CHECK(fnmatch("abc", "abd", 0) == FNM_NOMATCH);
    CHECK(fnmatch("", "", 0) == 0);
    CHECK(fnmatch("", "x", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a", "", 0) == FNM_NOMATCH);
    CHECK(fnmatch("hello world", "hello world", 0) == 0);
    CHECK(fnmatch("hello world", "hello_world", 0) == FNM_NOMATCH);

    CHECK(fnmatch("a?c", "abc", 0) == 0);
    CHECK(fnmatch("a?c", "ac", 0) == FNM_NOMATCH);
    CHECK(fnmatch("?", "", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a?c", "a/c", 0) == 0);
    CHECK(fnmatch("a?c", "a/c", FNM_PATHNAME) == FNM_NOMATCH);

    CHECK(fnmatch("*", "", 0) == 0);
    CHECK(fnmatch("*", "abc", 0) == 0);
    CHECK(fnmatch("a*c", "abbbc", 0) == 0);
    CHECK(fnmatch("a*c", "abbbd", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a*b*c", "aXbYc", 0) == 0);
    CHECK(fnmatch("a*b*c", "aXc", 0) == FNM_NOMATCH);
    CHECK(fnmatch("**", "x", 0) == 0);
    CHECK(fnmatch("*", "a/b", 0) == 0);
    CHECK(fnmatch("*", "a/b", FNM_PATHNAME) == FNM_NOMATCH);
    CHECK(fnmatch("a/*", "a/b", FNM_PATHNAME) == 0);
    CHECK(fnmatch("a/*/c", "a/b/c", FNM_PATHNAME) == 0);
    CHECK(fnmatch("a/*/c", "a/b/d/c", FNM_PATHNAME) == FNM_NOMATCH);

    CHECK(fnmatch("[abc]", "b", 0) == 0);
    CHECK(fnmatch("[abc]", "d", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[a-z]", "q", 0) == 0);
    CHECK(fnmatch("[a-z]", "Q", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[!a-z]", "Q", 0) == 0);
    CHECK(fnmatch("[!a-z]", "q", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[^a-z]", "Q", 0) == 0);
    CHECK(fnmatch("[^a-z]", "q", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[]]", "]", 0) == 0);
    CHECK(fnmatch("[a-c-e]", "-", 0) == 0);
    CHECK(fnmatch("[a-]", "-", 0) == 0);
    CHECK(fnmatch("[a]", "A", 0) == FNM_NOMATCH);

    CHECK(fnmatch("[[:alpha:]]", "Z", 0) == 0);
    CHECK(fnmatch("[[:alpha:]]", "5", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:digit:]]", "7", 0) == 0);
    CHECK(fnmatch("[[:digit:]]", "x", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:alnum:]]", "x", 0) == 0);
    CHECK(fnmatch("[[:upper:]]", "A", 0) == 0);
    CHECK(fnmatch("[[:upper:]]", "a", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:lower:]]", "a", 0) == 0);
    CHECK(fnmatch("[[:space:]]", "\t", 0) == 0);
    CHECK(fnmatch("[[:blank:]]", " ", 0) == 0);
    CHECK(fnmatch("[[:blank:]]", "\n", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:punct:]]", "!", 0) == 0);
    CHECK(fnmatch("[[:punct:]]", "a", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:print:]]", "~", 0) == 0);
    CHECK(fnmatch("[[:graph:]]", " ", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[[:cntrl:]]", "\n", 0) == 0);
    CHECK(fnmatch("[[:xdigit:]]", "F", 0) == 0);
    CHECK(fnmatch("[[:xdigit:]]", "G", 0) == FNM_NOMATCH);
    CHECK(fnmatch("[![:digit:]]", "a", 0) == 0);
    CHECK(fnmatch("[[.a.]]", "a", 0) == 0);
    CHECK(fnmatch("[[=a=]]", "a", 0) == 0);

    CHECK(fnmatch("a\\*b", "a*b", 0) == 0);
    CHECK(fnmatch("a\\*b", "axb", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a\\?c", "a?c", 0) == 0);
    CHECK(fnmatch("a\\?c", "abc", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a\\[b", "a[b", 0) == 0);
    CHECK(fnmatch("a\\\\b", "a\\b", 0) == 0);
    CHECK(fnmatch("a\\*b", "a*b", FNM_NOESCAPE) == FNM_NOMATCH);
    CHECK(fnmatch("a\\*b", "a\\*b", FNM_NOESCAPE) == 0);
    CHECK(fnmatch("[\\]]", "]", 0) == 0);

    CHECK(fnmatch("*", ".foo", FNM_PERIOD) == FNM_NOMATCH);
    CHECK(fnmatch("?foo", ".foo", FNM_PERIOD) == FNM_NOMATCH);
    CHECK(fnmatch("[.]foo", ".foo", FNM_PERIOD) == FNM_NOMATCH);
    CHECK(fnmatch(".*", ".foo", FNM_PERIOD) == 0);
    CHECK(fnmatch(".foo", ".foo", FNM_PERIOD) == 0);
    CHECK(fnmatch("a/*", "a/.b", FNM_PERIOD | FNM_PATHNAME) == FNM_NOMATCH);
    CHECK(fnmatch("a/.*", "a/.b", FNM_PERIOD | FNM_PATHNAME) == 0);
    CHECK(fnmatch("a/.b", "a/.b", FNM_PERIOD | FNM_PATHNAME) == 0);
    CHECK(fnmatch("a/?b", "a/.b", FNM_PERIOD | FNM_PATHNAME) == FNM_NOMATCH);
    CHECK(fnmatch("*", ".foo", 0) == 0);

    CHECK(fnmatch("a/b", "a/b/c", FNM_LEADING_DIR) == 0);
    CHECK(fnmatch("a/b", "a/b/c", 0) == FNM_NOMATCH);
    CHECK(fnmatch("a/b", "a/bc", FNM_LEADING_DIR) == FNM_NOMATCH);
    CHECK(fnmatch("a", "a/", FNM_LEADING_DIR) == 0);

    CHECK(fnmatch("abc", "ABC", FNM_CASEFOLD) == 0);
    CHECK(fnmatch("ABC", "abc", FNM_CASEFOLD) == 0);
    CHECK(fnmatch("a?c", "AXC", FNM_CASEFOLD) == 0);
    CHECK(fnmatch("[a-z]", "Q", FNM_CASEFOLD) == 0);
    CHECK(fnmatch("[!a-z]", "Q", FNM_CASEFOLD) == FNM_NOMATCH);
    CHECK(fnmatch("[[:upper:]]", "a", FNM_CASEFOLD) == FNM_NOMATCH);

    CHECK(fnmatch("[", "[", 0) == 0);
    CHECK(fnmatch("[abc", "[abc", 0) == 0);
    CHECK(fnmatch("a[b", "a[b", 0) == 0);
    CHECK(fnmatch("[", "a", 0) == FNM_NOMATCH);

    if (failures != 0) {
        printf("%d failure(s)\n", failures);

        return 1;
    }

    puts("fnmatch_test: ok");

    return 0;
}
