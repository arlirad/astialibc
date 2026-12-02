#include <fnmatch.h>

#include <stddef.h>

static unsigned char fold(unsigned char c) {
    if (c >= 'A' && c <= 'Z')
        return (unsigned char) (c - 'A' + 'a');

    return c;
}

static int byte_equal(unsigned char a, unsigned char b, int flags) {
    if (flags & FNM_CASEFOLD)
        return fold(a) == fold(b);

    return a == b;
}

static int ascii_alpha(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static int ascii_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

static int ascii_alnum(unsigned char c) {
    return ascii_alpha(c) || ascii_digit(c);
}

static int ascii_upper(unsigned char c) {
    return c >= 'A' && c <= 'Z';
}

static int ascii_lower(unsigned char c) {
    return c >= 'a' && c <= 'z';
}

static int ascii_space(unsigned char c) {
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static int ascii_blank(unsigned char c) {
    return c == ' ' || c == '\t';
}

static int ascii_cntrl(unsigned char c) {
    return c < 0x20 || c == 0x7f;
}

static int ascii_print(unsigned char c) {
    return c >= 0x20 && c <= 0x7e;
}

static int ascii_graph(unsigned char c) {
    return c >= 0x21 && c <= 0x7e;
}

static int ascii_punct(unsigned char c) {
    return ascii_graph(c) && !ascii_alnum(c);
}

static int ascii_xdigit(unsigned char c) {
    return ascii_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

static int name_is(const char* name, size_t length, const char* expected) {
    size_t index;

    for (index = 0; index < length; ++index) {
        if (name[index] != expected[index] || expected[index] == '\0')
            return 0;
    }

    return expected[length] == '\0';
}

static int class_match(const char* name, size_t length, unsigned char c) {
    if (name_is(name, length, "alpha"))
        return ascii_alpha(c);

    if (name_is(name, length, "digit"))
        return ascii_digit(c);

    if (name_is(name, length, "alnum"))
        return ascii_alnum(c);

    if (name_is(name, length, "upper"))
        return ascii_upper(c);

    if (name_is(name, length, "lower"))
        return ascii_lower(c);

    if (name_is(name, length, "space"))
        return ascii_space(c);

    if (name_is(name, length, "blank"))
        return ascii_blank(c);

    if (name_is(name, length, "punct"))
        return ascii_punct(c);

    if (name_is(name, length, "print"))
        return ascii_print(c);

    if (name_is(name, length, "graph"))
        return ascii_graph(c);

    if (name_is(name, length, "cntrl"))
        return ascii_cntrl(c);

    if (name_is(name, length, "xdigit"))
        return ascii_xdigit(c);

    return 0;
}

/*
 * Parse a bracket expression at *pattern (just past the '[').  On success
 * *pattern is advanced past the closing ']' and *matched reports whether ch
 * was a member.  A return of -1 means the expression has no closing bracket
 * and the caller must fall back to a literal '['.
 */
static int parse_bracket(const char** pattern, unsigned char ch, int flags, int* matched) {
    const char* p      = *pattern;
    int         negate = 0;
    int         first  = 1;
    int         found  = 0;
    int         any    = 0;

    if (*p == '!' || *p == '^') {
        negate = 1;
        ++p;
    }

    while (*p) {
        if (*p == ']' && !first)
            break;

        first = 0;
        any   = 1;

        if (*p == '[' && (p[1] == ':' || p[1] == '.' || p[1] == '=')) {
            char        kind  = p[1];
            const char* close = p + 2;

            while (*close && !(close[0] == kind && close[1] == ']')) {
                ++close;
            }

            if (!*close)
                return -1;

            if (kind == ':') {
                if (class_match(p + 2, (size_t) (close - (p + 2)), ch))
                    found = 1;
            }
            else {
                unsigned char literal = (unsigned char) p[2];

                if (byte_equal(literal, ch, flags))
                    found = 1;
            }

            p = close + 2;

            continue;
        }

        {
            unsigned char low = (unsigned char) *p++;

            if (low == '\\' && !(flags & FNM_NOESCAPE) && *p)
                low = (unsigned char) *p++;

            if (*p == '-' && p[1] != ']' && p[1] != '\0') {
                unsigned char high;

                ++p;
                high = (unsigned char) *p++;

                if (high == '\\' && !(flags & FNM_NOESCAPE) && *p)
                    high = (unsigned char) *p++;

                if (flags & FNM_CASEFOLD) {
                    low  = fold(low);
                    high = fold(high);
                }

                {
                    unsigned char value = (flags & FNM_CASEFOLD) ? fold(ch) : ch;

                    if (low <= high) {
                        if (value >= low && value <= high)
                            found = 1;
                    }
                    else if (value >= high && value <= low) {
                        found = 1;
                    }
                }
            }
            else if (byte_equal(low, ch, flags)) {
                found = 1;
            }
        }
    }

    if (*p != ']' || !any)
        return -1;

    *pattern = p + 1;
    *matched = negate ? !found : found;

    return 0;
}

static int at_component_start(const char* string, const char* base, int flags) {
    if (string == base)
        return 1;

    return (flags & FNM_PATHNAME) && string[-1] == '/';
}

static int match_pattern(const char* pattern, const char* string, const char* base, int flags) {
    while (*pattern) {
        unsigned char pc = (unsigned char) *pattern;

        switch (pc) {
            case '?':
                if (*string == '\0')
                    return FNM_NOMATCH;

                if ((flags & FNM_PATHNAME) && *string == '/')
                    return FNM_NOMATCH;

                if ((flags & FNM_PERIOD) && *string == '.' &&
                    at_component_start(string, base, flags))
                    return FNM_NOMATCH;

                ++pattern;
                ++string;
                break;

            case '*':
                while (*pattern == '*') {
                    ++pattern;
                }

                if (*pattern == '\0') {
                    if ((flags & FNM_PERIOD) && *string == '.' &&
                        at_component_start(string, base, flags))
                        return FNM_NOMATCH;

                    if (flags & FNM_PATHNAME) {
                        while (*string && *string != '/') {
                            ++string;
                        }

                        if (*string == '\0')
                            return 0;

                        if ((flags & FNM_LEADING_DIR) && *string == '/')
                            return 0;

                        return FNM_NOMATCH;
                    }

                    return 0;
                }

                for (;;) {
                    if (match_pattern(pattern, string, base, flags) == 0)
                        return 0;

                    if (*string == '\0')
                        return FNM_NOMATCH;

                    if ((flags & FNM_PATHNAME) && *string == '/')
                        return FNM_NOMATCH;

                    if ((flags & FNM_PERIOD) && *string == '.' &&
                        at_component_start(string, base, flags))
                        return FNM_NOMATCH;

                    ++string;
                }

            case '[': {
                const char* after   = pattern + 1;
                int         matched = 0;

                if (parse_bracket(&after, (unsigned char) *string, flags, &matched) == 0) {
                    if (*string == '\0')
                        return FNM_NOMATCH;

                    if ((flags & FNM_PATHNAME) && *string == '/')
                        return FNM_NOMATCH;

                    if ((flags & FNM_PERIOD) && *string == '.' &&
                        at_component_start(string, base, flags))
                        return FNM_NOMATCH;

                    if (!matched)
                        return FNM_NOMATCH;

                    pattern = after;
                    ++string;
                    break;
                }

                if (*string != '[')
                    return FNM_NOMATCH;

                ++pattern;
                ++string;
                break;
            }

            case '\\':
                if (!(flags & FNM_NOESCAPE) && pattern[1] != '\0') {
                    if (!byte_equal((unsigned char) pattern[1], (unsigned char) *string, flags))
                        return FNM_NOMATCH;

                    pattern += 2;
                    ++string;
                    break;
                }

                if (!byte_equal(pc, (unsigned char) *string, flags))
                    return FNM_NOMATCH;

                ++pattern;
                ++string;
                break;

            default:
                if (!byte_equal(pc, (unsigned char) *string, flags))
                    return FNM_NOMATCH;

                ++pattern;
                ++string;
                break;
        }
    }

    if (*string == '\0')
        return 0;

    if ((flags & FNM_LEADING_DIR) && *string == '/')
        return 0;

    return FNM_NOMATCH;
}

int fnmatch(const char* pattern, const char* string, int flags) {
    return match_pattern(pattern, string, string, flags);
}
