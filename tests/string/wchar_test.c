#include <errno.h>
#include <langinfo.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static int fails;

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            fails++;                                               \
        }                                                          \
    } while (0)

static void test_mb_cur_max(void) {
    CHECK(MB_CUR_MAX == 4);
}

static void test_mbrlen(void) {
    mbstate_t state = {0};

    char ascii = 'A';
    char nul   = '\0';
    char high  = (char) 0x80;

    state.pending = 1;

    CHECK(mbrlen(NULL, 0, &state) == 0);
    CHECK(state.pending == 0);

    CHECK(mbrlen(&nul, 1, NULL) == 0);
    CHECK(mbrlen(&ascii, 1, NULL) == 1);
    CHECK(mbrlen(&ascii, 0, NULL) == (size_t) -2);

    errno = 0;

    CHECK(mbrlen(&high, 1, NULL) == (size_t) -1);
    CHECK(errno == EILSEQ);
}

static void test_ascii_conversion(void) {
    mbstate_t state = {0};

    wchar_t wc     = 0;
    char    buf[2] = {0, 0};
    char    high   = (char) 0x80;

    CHECK(mbrtowc(&wc, "A", 1, &state) == 1 && wc == L'A');
    CHECK(mbrtowc(&wc, "", 1, &state) == 0 && wc == L'\0');
    CHECK(mbrtowc(&wc, "A", 0, &state) == (size_t) -2);

    errno = 0;

    CHECK(mbrtowc(&wc, &high, 1, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);

    CHECK(wcrtomb(buf, L'A', &state) == 1 && buf[0] == 'A');
    CHECK(wcrtomb(NULL, L'A', &state) == 1);

    errno = 0;

    CHECK(wcrtomb(buf, (wchar_t) 0xe9, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);
}

static void test_mbsrtowcs_size_query(void) {
    const char* src    = "abc";
    const char* before = src;
    mbstate_t   state  = {0};

    CHECK(mbsrtowcs(NULL, &src, 0, &state) == 3);
    CHECK(src == before);

    src    = "\x80";
    before = src;
    errno  = 0;

    CHECK(mbsrtowcs(NULL, &src, 0, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);
    CHECK(src == before);
}

static void test_mbsrtowcs_conversion(void) {
    wchar_t buf[4] = {0, 0, 0, 0};

    const char* src   = "abc";
    mbstate_t   state = {0};

    CHECK(mbsrtowcs(buf, &src, 4, &state) == 3);
    CHECK(buf[0] == L'a' && buf[1] == L'b' && buf[2] == L'c' && buf[3] == L'\0');
    CHECK(src == NULL);

    src = "abcd";

    CHECK(mbsrtowcs(buf, &src, 2, &state) == 2);
    CHECK(buf[0] == L'a' && buf[1] == L'b');
    CHECK(src != NULL && src[0] == 'c');

    src   = "a\x80";
    errno = 0;

    CHECK(mbsrtowcs(buf, &src, 4, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);
}

static void test_wcsrtombs_size_query(void) {
    const wchar_t invalid[] = {0xe9, L'\0'};

    const wchar_t* src    = L"abc";
    const wchar_t* before = src;

    CHECK(wcsrtombs(NULL, &src, 0, NULL) == 3);
    CHECK(src == before);

    src    = invalid;
    before = src;
    errno  = 0;

    CHECK(wcsrtombs(NULL, &src, 0, NULL) == (size_t) -1);
    CHECK(errno == EILSEQ);
    CHECK(src == before);
}

static void test_wcsrtombs_conversion(void) {
    const wchar_t invalid[] = {L'a', 0xe9, L'\0'};
    char          buf[4]    = {0, 0, 0, 0};

    const wchar_t* src = L"abc";

    CHECK(wcsrtombs(buf, &src, 4, NULL) == 3);
    CHECK(buf[0] == 'a' && buf[1] == 'b' && buf[2] == 'c' && buf[3] == '\0');
    CHECK(src == NULL);

    src = L"abcd";

    CHECK(wcsrtombs(buf, &src, 2, NULL) == 2);
    CHECK(buf[0] == 'a' && buf[1] == 'b');
    CHECK(src != NULL && src[0] == L'c');

    src   = invalid;
    errno = 0;

    CHECK(wcsrtombs(buf, &src, 4, NULL) == (size_t) -1);
    CHECK(errno == EILSEQ);
}

static void test_wcrtomb_invalid_wide_char(void) {
    static const wchar_t invalid[] = {(wchar_t) -1, (wchar_t) -2, (wchar_t) WEOF,
                                      (wchar_t) 0x80, (wchar_t) 0x110000};

    mbstate_t state = {0};

    size_t i;

    for (i = 0; i < sizeof invalid / sizeof invalid[0]; i++) {
        unsigned char buf[4] = {0xaa, 0xaa, 0xaa, 0xaa};

        errno = 0;

        CHECK(wcrtomb((char*) &buf[1], invalid[i], &state) == (size_t) -1);
        CHECK(errno == EILSEQ);
        CHECK(buf[0] == 0xaa && buf[1] == 0xaa && buf[2] == 0xaa && buf[3] == 0xaa);
    }
}

static void test_wcrtomb_valid_wide_char(void) {
    unsigned char buf[3] = {0xaa, 0xaa, 0xaa};

    mbstate_t state = {0};

    CHECK(wcrtomb((char*) &buf[1], L'A', &state) == 1);
    CHECK(buf[0] == 0xaa && buf[1] == 'A' && buf[2] == 0xaa);
    CHECK(wcrtomb(NULL, L'x', &state) == 1);
}

static void test_wcsrtombs_invalid_wide_char(void) {
    const wchar_t input[] = {L'a', L'b', (wchar_t) -2, L'c', L'\0'};

    const wchar_t* src = input;
    const wchar_t* before;

    unsigned char buf[6] = {0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa};

    mbstate_t state = {0};

    errno = 0;

    CHECK(wcsrtombs((char*) &buf[1], &src, 4, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);
    CHECK(buf[0] == 0xaa);
    CHECK(buf[1] == 'a' && buf[2] == 'b');
    CHECK(buf[3] == 0xaa && buf[4] == 0xaa && buf[5] == 0xaa);

    src    = input;
    before = src;
    errno  = 0;

    CHECK(wcsrtombs(NULL, &src, 0, &state) == (size_t) -1);
    CHECK(errno == EILSEQ);
    CHECK(src == before);
}

static void test_wcwidth(void) {
    int c;

    CHECK(wcwidth(L'\0') == 0);

    for (c = 0x20; c <= 0x7e; c++) {
        CHECK(wcwidth((wchar_t) c) == 1);
    }

    for (c = 0x01; c <= 0x1f; c++) {
        CHECK(wcwidth((wchar_t) c) == -1);
    }

    CHECK(wcwidth((wchar_t) 0x7f) == -1);
    CHECK(wcwidth((wchar_t) 0x80) == -1);
    CHECK(wcwidth((wchar_t) 0xe9) == 1);
    CHECK(wcwidth((wchar_t) 0x0301) == 0);
    CHECK(wcwidth((wchar_t) 0x4e2d) == 2);
    CHECK(wcwidth((wchar_t) 0x1f600) == 2);
}

static void test_utf8_locale(void) {
    mbstate_t state = {0};

    CHECK(setlocale(LC_CTYPE, "C.UTF-8") != NULL);
    CHECK(strcmp(nl_langinfo(CODESET), "UTF-8") == 0);

    wchar_t wc = 0;

    CHECK(mbrtowc(&wc, "\xc3\xa9", 2, &state) == 2 && wc == 0x00e9);
    CHECK(mbrtowc(&wc, "\xe2\x82\xac", 3, &state) == 3 && wc == 0x20ac);
    CHECK(mbrtowc(&wc, "\xf0\x9f\x98\x80", 4, &state) == 4 && wc == 0x1f600);
    CHECK(mbrtowc(&wc, "\xc3", 1, &state) == (size_t) -2);

    errno = 0;

    CHECK(mbrtowc(&wc, "\xc0\xaf", 2, &state) == (size_t) -1 && errno == EILSEQ);

    char buffer[4] = {0};

    CHECK(wcrtomb(buffer, 0x00e9, &state) == 2 && memcmp(buffer, "\xc3\xa9", 2) == 0);
    CHECK(wcrtomb(buffer, 0x20ac, &state) == 3 && memcmp(buffer, "\xe2\x82\xac", 3) == 0);
    CHECK(wcrtomb(buffer, 0x1f600, &state) == 4 &&
          memcmp(buffer, "\xf0\x9f\x98\x80", 4) == 0);

    CHECK(mbtowc(&wc, "\xe2\x82\xac", 3) == 3 && wc == 0x20ac);
    CHECK(wctomb(buffer, 0x20ac) == 3);

    CHECK(setlocale(LC_CTYPE, "C") != NULL);
    CHECK(strcmp(nl_langinfo(CODESET), "ANSI_X3.4-1968") == 0);

    errno = 0;

    CHECK(mbrtowc(&wc, "\xc3\xa9", 2, &state) == (size_t) -1 && errno == EILSEQ);
}

static void test_wcstol(void) {
    wchar_t* end = NULL;

    CHECK(wcstol(L"123", &end, 10) == 123);
    CHECK(*end == 0);
    CHECK(wcstol(L"-45", NULL, 10) == -45);
    CHECK(wcstol(L"+7", NULL, 10) == 7);
    CHECK(wcstol(L"0x1f", &end, 16) == 31);
    CHECK(*end == 0);
    CHECK(wcstol(L"0x1f", NULL, 0) == 31);
    CHECK(wcstol(L"0755", NULL, 0) == 493);
    CHECK(wcstol(L"\t\n 42xyz", &end, 10) == 42);
    CHECK(end[0] == L'x');
    CHECK(wcstol(L"xyz", &end, 10) == 0);
    CHECK(end[0] == L'x');
    CHECK(wcstol(L"z", NULL, 36) == 35);
    CHECK(wcstol(L"0x", &end, 16) == 0);
    CHECK(end[0] == L'x');
    CHECK(wcstol(L"0xg", &end, 16) == 0);
    CHECK(end[0] == L'x');
    CHECK(wcstol(L"0x", &end, 0) == 0);
    CHECK(end[0] == L'x');
    CHECK(wcstol(L"0", &end, 10) == 0);
    CHECK(end[0] == 0);
    CHECK(wcstol(L"7", &end, 0) == 7);
    CHECK(end[0] == 0);

    errno = 0;

    CHECK(wcstol(L"999999999999999999999999999", NULL, 10) == LONG_MAX);
    CHECK(errno == ERANGE);

    errno = 0;

    CHECK(wcstol(L"-999999999999999999999999999", NULL, 10) == LONG_MIN);
    CHECK(errno == ERANGE);
}

int main(void) {
    test_mb_cur_max();
    test_mbrlen();
    test_ascii_conversion();
    test_mbsrtowcs_size_query();
    test_mbsrtowcs_conversion();
    test_wcsrtombs_size_query();
    test_wcsrtombs_conversion();
    test_wcrtomb_invalid_wide_char();
    test_wcrtomb_valid_wide_char();
    test_wcsrtombs_invalid_wide_char();
    test_wcstol();
    test_wcwidth();
    test_utf8_locale();

    if (fails)
        printf("wchar_test: %d failure(s)\n", fails);

    return fails != 0;
}
