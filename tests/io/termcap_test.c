#include <string.h>
#include <termcap.h>

static char   captured[64];
static size_t captured_length;

static int capture(int character) {
    if (captured_length + 1 < sizeof captured)
        captured[captured_length++] = (char) character;

    return character;
}

static int expect_string(const char* capability, const char* expected) {
    const char* value = tgetstr((char*) capability, (char**) 0);

    return value != (const char*) 0 && strcmp(value, expected) == 0;
}

int main(void) {
    if (tgetent((char*) 0, "xterm-256color") != 1)
        return 1;

    /* ZLE erases with a cursor-left over the character and a space. */
    if (!expect_string("le", "\b") || !expect_string("bc", "\b"))
        return 2;

    if (!expect_string("cl", "\033[H\033[2J"))
        return 3;

    if (!expect_string("cm", "\033[%i%d;%dH"))
        return 4;

    if (strcmp(tgoto("\033[%i%d;%dH", 5, 3), "\033[6;4H") != 0)
        return 5;

    if (tgetnum("co") != 80 || tgetnum("li") != 24 || tgetnum("am") != -1)
        return 6;

    if (tgetflag("am") != 1 || tgetflag("bs") != 1 || tgetflag("zz") != 0)
        return 7;

    /* An area supplied by the caller receives the decoded string. */
    char  pool[64];
    char* area = pool;

    if (tgetstr("le", &area) == (char*) 0 || area == pool || strcmp(pool, "\b") != 0)
        return 8;

    if (tputs("a$<5>b", 1, capture) != 0 || captured_length != 2 ||
        strcmp(captured, "ab") != 0)
        return 9;

    char buffer[1024];

    if (tgetent(buffer, "dumb") != 1 || strcmp(buffer, "co#80:li#24:") != 0)
        return 10;

    if (tgetstr("cl", (char**) 0) != (char*) 0)
        return 11;

    /* Anything unknown is still the same ANSI console. */
    if (tgetent((char*) 0, "made-up-terminal") != 1 || !expect_string("le", "\b"))
        return 12;

    return 0;
}
