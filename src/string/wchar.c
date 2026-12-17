#include "internal/locale.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

int mbsinit(const mbstate_t* state) {
    return state == NULL || state->pending == 0;
}

size_t wcslen(const wchar_t* s) {
    size_t n = 0;

    while (s[n] != L'\0') {
        n++;
    }

    return n;
}

int wcscoll(const wchar_t* a, const wchar_t* b) {
    /* The C locale collation order is the code-unit order. */
    return wcscmp(a, b);
}

int wcscmp(const wchar_t* a, const wchar_t* b) {
    while (*a != L'\0' && *a == *b) {
        a++;
        b++;
    }

    return *a == *b ? 0 : (*a < *b ? -1 : 1);
}

int wcsncmp(const wchar_t* a, const wchar_t* b, size_t n) {
    while (n != 0 && *a != L'\0' && *a == *b) {
        a++;
        b++;
        n--;
    }

    return n == 0 || *a == *b ? 0 : (*a < *b ? -1 : 1);
}

wchar_t* wcscpy(wchar_t* dst, const wchar_t* src) {
    wchar_t* result = dst;

    while ((*dst++ = *src++) != L'\0') {
        ;
    }

    return result;
}

wchar_t* wcsncpy(wchar_t* dst, const wchar_t* src, size_t n) {
    size_t i = 0;

    while (i < n && src[i] != L'\0') {
        dst[i] = src[i];

        i++;
    }

    while (i < n) {
        dst[i++] = L'\0';
    }

    return dst;
}

wchar_t* wcscat(wchar_t* dst, const wchar_t* src) {
    wcscpy(dst + wcslen(dst), src);

    return dst;
}

wchar_t* wcschr(const wchar_t* s, wchar_t c) {
    do {
        if (*s == c)
            return (wchar_t*) s;
    } while (*s++ != L'\0');

    return NULL;
}

wchar_t* wcsrchr(const wchar_t* s, wchar_t c) {
    const wchar_t* result = NULL;

    do {
        if (*s == c)
            result = s;
    } while (*s++ != L'\0');

    return (wchar_t*) result;
}

wchar_t* wcsstr(const wchar_t* haystack, const wchar_t* needle) {
    size_t n = wcslen(needle);
    if (n == 0)
        return (wchar_t*) haystack;

    while (*haystack != L'\0') {
        if (wcsncmp(haystack, needle, n) == 0)
            return (wchar_t*) haystack;

        haystack++;
    }

    return NULL;
}

size_t wcsspn(const wchar_t* s, const wchar_t* accept) {
    size_t n = 0;

    while (s[n] != L'\0' && wcschr(accept, s[n]) != NULL) {
        n++;
    }

    return n;
}

size_t wcscspn(const wchar_t* s, const wchar_t* reject) {
    size_t n = 0;

    while (s[n] != L'\0' && wcschr(reject, s[n]) == NULL) {
        n++;
    }

    return n;
}

wchar_t* wcspbrk(const wchar_t* s, const wchar_t* accept) {
    while (*s != L'\0') {
        if (wcschr(accept, *s) != NULL)
            return (wchar_t*) s;

        s++;
    }

    return NULL;
}

wchar_t* wcstok(wchar_t* s, const wchar_t* delimiters, wchar_t** state) {
    wchar_t* end;

    if (s == NULL)
        s = *state;

    if (s == NULL)
        return NULL;

    s += wcsspn(s, delimiters);

    if (*s == L'\0') {
        *state = NULL;

        return NULL;
    }

    end = s + wcscspn(s, delimiters);

    if (*end != L'\0') {
        *end   = L'\0';
        *state = end + 1;
    }
    else {
        *state = NULL;
    }

    return s;
}

wchar_t* wmemcpy(wchar_t* dst, const wchar_t* src, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        dst[i] = src[i];
    }

    return dst;
}

wchar_t* wmemmove(wchar_t* dst, const wchar_t* src, size_t n) {
    if (dst < src) {
        size_t i;

        for (i = 0; i < n; i++) {
            dst[i] = src[i];
        }
    }
    else if (dst > src) {
        while (n != 0) {
            n--;

            dst[n] = src[n];
        }
    }

    return dst;
}

wchar_t* wmemset(wchar_t* dst, wchar_t c, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        dst[i] = c;
    }

    return dst;
}

int wmemcmp(const wchar_t* a, const wchar_t* b, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    }

    return 0;
}

wchar_t* wmemchr(const wchar_t* s, wchar_t c, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        if (s[i] == c)
            return (wchar_t*) (s + i);
    }

    return NULL;
}

int btowc(int c) {
    if (c == EOF)
        return WEOF;

    return (unsigned char) c < 0x80 ? (unsigned char) c : WEOF;
}

int wctob(wint_t c) {
    return c < 0x80 ? (int) c : EOF;
}

int wcswidth(const wchar_t* text, size_t count) {
    int width = 0;

    if (text == NULL)
        return -1;

    for (size_t index = 0; index < count && text[index] != L'\0'; ++index) {
        const int cell = wcwidth(text[index]);

        if (cell < 0 || width > 2147483647 - cell)
            return -1;

        width += cell;
    }

    return width;
}

int wcwidth(wchar_t wc) {
    const unsigned long value = (unsigned long) wc;
    if (value == 0)
        return 0;

    if (value < 0x20 || (value >= 0x7f && value < 0xa0))
        return -1;

    /* Combining marks and zero-width formatting characters take no cell. */
    if ((value >= 0x0300 && value <= 0x036f) || (value >= 0x1ab0 && value <= 0x1aff) ||
        (value >= 0x1dc0 && value <= 0x1dff) || (value >= 0x20b0 && value <= 0x20ff) ||
        (value >= 0xfe00 && value <= 0xfe0f) || (value >= 0xfe20 && value <= 0xfe2f) ||
        (value >= 0x200b && value <= 0x200f) || value == 0xfeff)
        return 0;

    /* East Asian wide/fullwidth blocks and emoji. */
    if ((value >= 0x1100 && value <= 0x115f) || (value >= 0x2e80 && value <= 0x303e) ||
        (value >= 0x3041 && value <= 0x33ff) || (value >= 0x3400 && value <= 0x4dbf) ||
        (value >= 0x4e00 && value <= 0x9fff) || (value >= 0xa000 && value <= 0xa4cf) ||
        (value >= 0xac00 && value <= 0xd7a3) || (value >= 0xf900 && value <= 0xfaff) ||
        (value >= 0xfe30 && value <= 0xfe6f) || (value >= 0xff00 && value <= 0xff60) ||
        (value >= 0xffe0 && value <= 0xffe6) || (value >= 0x1f300 && value <= 0x1faff) ||
        (value >= 0x20000 && value <= 0x3fffd))
        return 2;

    return 1;
}

size_t mbrlen(const char* src, size_t n, mbstate_t* state) {
    if (src == NULL) {
        if (state != NULL)
            state->pending = 0;

        return 0;
    }

    return mbrtowc(NULL, src, n, state);
}

/* Decode one UTF-8 sequence.  Returns its length, -1 for an invalid sequence
   and -2 when the buffer ends in the middle of one. */
static int utf8_decode(const char* src, size_t n, wchar_t* dst) {
    const unsigned char* bytes = (const unsigned char*) src;

    const unsigned first = bytes[0];

    unsigned value;
    unsigned minimum;
    int      length;

    if (first < 0x80) {
        *dst = (wchar_t) first;

        return 1;
    }

    if ((first & 0xe0) == 0xc0) {
        value   = first & 0x1f;
        minimum = 0x80;
        length  = 2;
    }
    else if ((first & 0xf0) == 0xe0) {
        value   = first & 0x0f;
        minimum = 0x800;
        length  = 3;
    }
    else if ((first & 0xf8) == 0xf0) {
        value   = first & 0x07;
        minimum = 0x10000;
        length  = 4;
    }
    else {
        return -1;
    }

    if (n < (size_t) length)
        return -2;

    for (int i = 1; i < length; ++i) {
        if ((bytes[i] & 0xc0) != 0x80)
            return -1;

        value = (value << 6) | (bytes[i] & 0x3f);
    }

    if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
        return -1;

    *dst = (wchar_t) value;

    return length;
}

/* Encode one value as UTF-8; returns the length or -1. */
static int utf8_encode(wchar_t wc, char* dst) {
    const unsigned value = (unsigned) wc;

    if (value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
        return -1;

    if (value < 0x80) {
        dst[0] = (char) value;

        return 1;
    }

    if (value < 0x800) {
        dst[0] = (char) (0xc0 | (value >> 6));
        dst[1] = (char) (0x80 | (value & 0x3f));

        return 2;
    }

    if (value < 0x10000) {
        dst[0] = (char) (0xe0 | (value >> 12));
        dst[1] = (char) (0x80 | ((value >> 6) & 0x3f));
        dst[2] = (char) (0x80 | (value & 0x3f));

        return 3;
    }

    dst[0] = (char) (0xf0 | (value >> 18));
    dst[1] = (char) (0x80 | ((value >> 12) & 0x3f));
    dst[2] = (char) (0x80 | ((value >> 6) & 0x3f));
    dst[3] = (char) (0x80 | (value & 0x3f));

    return 4;
}

size_t mbrtowc(wchar_t* dst, const char* src, size_t n, mbstate_t* state) {
    (void) state;

    if (src == NULL)
        return 0;

    if (n == 0)
        return (size_t) -2;

    if (!__astia_locale_is_utf8()) {
        if ((unsigned char) src[0] >= 0x80) {
            errno = EILSEQ;

            return (size_t) -1;
        }

        if (dst != NULL)
            *dst = (wchar_t) (unsigned char) src[0];

        return src[0] == '\0' ? 0 : 1;
    }

    wchar_t value;

    const int length = utf8_decode(src, n, &value);

    if (length < 0) {
        if (length == -1)
            errno = EILSEQ;

        return length == -1 ? (size_t) -1 : (size_t) -2;
    }

    if (dst != NULL)
        *dst = value;

    return value == L'\0' ? 0 : (size_t) length;
}

static int ascii_wchar_valid(wchar_t wc) {
    return (wint_t) wc <= 0x7f;
}

size_t wcrtomb(char* dst, wchar_t wc, mbstate_t* state) {
    (void) state;

    if (dst == NULL)
        return 1;

    if (!__astia_locale_is_utf8()) {
        if (!ascii_wchar_valid(wc)) {
            errno = EILSEQ;

            return (size_t) -1;
        }

        *dst = (char) wc;

        return 1;
    }

    const int length = utf8_encode(wc, dst);
    if (length < 0) {
        errno = EILSEQ;

        return (size_t) -1;
    }

    return (size_t) length;
}

size_t mbsrtowcs(wchar_t* dst, const char** src, size_t n, mbstate_t* state) {
    const char* cursor = *src;

    size_t count = 0;

    for (;;) {
        if (dst != NULL && count == n) {
            *src = cursor;

            return count;
        }

        const size_t available = strlen(cursor) + 1;
        size_t       result =
            mbrtowc(dst != NULL ? dst + count : NULL, cursor, available, state);

        if (result == (size_t) -1 || result == (size_t) -2) {
            if (result == (size_t) -2)
                errno = EILSEQ;

            return (size_t) -1;
        }

        if (result == 0) {
            if (dst != NULL)
                *src = NULL;

            return count;
        }

        cursor += result;

        count++;
    }
}

size_t wcsrtombs(char* dst, const wchar_t** src, size_t n, mbstate_t* state) {
    const wchar_t* cursor = *src;

    size_t count = 0;

    (void) state;

    for (;;) {
        char   encoded[4];
        size_t length = wcrtomb(encoded, *cursor, NULL);

        if (length == (size_t) -1)
            return (size_t) -1;

        if (dst == NULL) {
            if (*cursor == L'\0')
                return count;

            cursor++;

            count += length;

            continue;
        }

        if (count + length > n) {
            *src = cursor;

            return count;
        }

        memcpy(dst + count, encoded, length);

        count += length;

        if (*cursor == L'\0') {
            *src = NULL;

            return count - 1;
        }

        cursor++;
    }
}

int mblen(const char* src, size_t n) {
    size_t result = mbrtowc(NULL, src, n, NULL);

    return result == (size_t) -1 || result == (size_t) -2
               ? (result == (size_t) -2 ? -1 : -1)
               : (int) result;
}

int mbtowc(wchar_t* dst, const char* src, size_t n) {
    size_t result = mbrtowc(dst, src, n, NULL);

    return result == (size_t) -1 || result == (size_t) -2 ? -1 : (int) result;
}

int wctomb(char* dst, wchar_t wc) {
    size_t result = wcrtomb(dst, wc, NULL);

    return result == (size_t) -1 ? -1 : (int) result;
}

size_t mbstowcs(wchar_t* dst, const char* src, size_t n) {
    const char* p = src;

    return mbsrtowcs(dst, &p, n, NULL);
}

size_t wcstombs(char* dst, const wchar_t* src, size_t n) {
    const wchar_t* p = src;

    return wcsrtombs(dst, &p, n, NULL);
}

static int ascii_wctype(wint_t c, wctype_t desc) {
    if (c > 0x7f)
        return 0;

    switch (desc) {
    case 1:
        return isalnum((int) c);
    case 2:
        return isalpha((int) c);
    case 3:
        return isblank((int) c);
    case 4:
        return iscntrl((int) c);
    case 5:
        return isdigit((int) c);
    case 6:
        return isgraph((int) c);
    case 7:
        return islower((int) c);
    case 8:
        return isprint((int) c);
    case 9:
        return ispunct((int) c);
    case 10:
        return isspace((int) c);
    case 11:
        return isupper((int) c);
    case 12:
        return isxdigit((int) c);
    default:
        return 0;
    }
}

#define WCTYPE_FN(name, desc)         \
    int name(wint_t c) {              \
        return ascii_wctype(c, desc); \
    }
WCTYPE_FN(iswalnum, 1)
WCTYPE_FN(iswalpha, 2)
WCTYPE_FN(iswblank, 3)
WCTYPE_FN(iswcntrl, 4)
WCTYPE_FN(iswdigit, 5)
WCTYPE_FN(iswgraph, 6)
WCTYPE_FN(iswlower, 7)
WCTYPE_FN(iswprint, 8)
WCTYPE_FN(iswpunct, 9)
WCTYPE_FN(iswspace, 10)
WCTYPE_FN(iswupper, 11)
WCTYPE_FN(iswxdigit, 12)

wint_t towlower(wint_t c) {
    return c < 128 ? (wint_t) tolower((int) c) : c;
}

wint_t towupper(wint_t c) {
    return c < 128 ? (wint_t) toupper((int) c) : c;
}

wctype_t wctype(const char* name) {
    static const char* const names[] = {"",      "alnum", "alpha", "blank", "cntrl",
                                        "digit", "graph", "lower", "print", "punct",
                                        "space", "upper", "xdigit"};

    size_t i;

    for (i = 1; i < sizeof names / sizeof names[0]; i++) {
        if (strcmp(name, names[i]) == 0)
            return (wctype_t) i;
    }

    return 0;
}

int iswctype(wint_t c, wctype_t desc) {
    return ascii_wctype(c, desc);
}

wctrans_t wctrans(const char* name) {
    if (strcmp(name, "tolower") == 0)
        return 1;

    if (strcmp(name, "toupper") == 0)
        return 2;

    return 0;
}

wint_t towctrans(wint_t c, wctrans_t desc) {
    return desc == 1 ? towlower(c) : desc == 2 ? towupper(c) : c;
}

wint_t putwc(wchar_t c, FILE* stream) {
    /* The C locale encodes every character in one byte. */
    if ((unsigned long) c > 0xff || stream == NULL) {
        errno = EILSEQ;

        return WEOF;
    }

    int written = fputc((int) (unsigned char) c, stream);

    return written == EOF ? WEOF : (wint_t) c;
}

long wcstol(const wchar_t* nptr, wchar_t** endptr, int base) {
    const wchar_t* cursor = nptr;

    int           negative = 0;
    int           overflow = 0;
    unsigned long value    = 0;

    if (base != 0 && (base < 2 || base > 36)) {
        if (endptr != NULL)
            *endptr = (wchar_t*) nptr;

        errno = EINVAL;

        return 0;
    }

    while (iswspace(*cursor)) {
        cursor++;
    }

    if (*cursor == L'+' || *cursor == L'-') {
        negative = *cursor == L'-';

        cursor++;
    }

    const int hex_digit_follows = (cursor[2] >= L'0' && cursor[2] <= L'9') ||
                                  (cursor[2] >= L'a' && cursor[2] <= L'f') ||
                                  (cursor[2] >= L'A' && cursor[2] <= L'F');

    if ((base == 0 || base == 16) && cursor[0] == L'0' &&
        (cursor[1] == L'x' || cursor[1] == L'X') && hex_digit_follows) {
        cursor += 2;
        base = 16;
    }
    else if (base == 0 && cursor[0] == L'0') {
        base = 8;
    }
    else if (base == 0) {
        base = 10;
    }

    const wchar_t* digits = cursor;

    for (;; cursor++) {
        int digit;

        if (*cursor >= L'0' && *cursor <= L'9')
            digit = (int) (*cursor - L'0');
        else if (*cursor >= L'a' && *cursor <= L'z')
            digit = (int) (*cursor - L'a') + 10;
        else if (*cursor >= L'A' && *cursor <= L'Z')
            digit = (int) (*cursor - L'A') + 10;
        else
            break;

        if (digit >= base)
            break;

        const unsigned long limit =
            negative ? (unsigned long) LONG_MAX + 1 : (unsigned long) LONG_MAX;

        if (overflow || value > (limit - (unsigned long) digit) / (unsigned long) base) {
            overflow = 1;
            value    = limit;
        }
        else {
            value = value * (unsigned long) base + (unsigned long) digit;
        }
    }

    if (endptr != NULL)
        *endptr = (wchar_t*) (cursor == digits ? nptr : cursor);

    if (overflow) {
        errno = ERANGE;

        return negative ? LONG_MIN : LONG_MAX;
    }

    return negative ? (value > (unsigned long) LONG_MAX ? LONG_MIN : -(long) value)
                    : (long) value;
}
