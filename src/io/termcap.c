#include <string.h>
#include <termcap.h>

/*
 * Astia's console is a fixed ANSI/xterm-compatible UART.  Rather than read a
 * terminfo database (there is none in the image) the library ships the
 * capabilities of that terminal.  Unknown names are treated as the same ANSI
 * console, and "dumb" gets the minimal entry so callers can tell the two
 * apart.
 *
 * This is what lets zsh's ZLE move the cursor and erase characters instead
 * of padding with spaces.
 */

static const char ansi_entry[] = "co#80:li#24:am:bs:km:mi:ms:xn:"
                                 "cl=\033[H\033[2J:"
                                 "ce=\033[K:"
                                 "cm=\033[%i%d;%dH:"
                                 "ho=\033[H:"
                                 "le=\b:"
                                 "bc=\b:"
                                 "nd=\033[C:"
                                 "up=\033[A:"
                                 "do=\n:"
                                 "cr=\r:"
                                 "sf=\n:"
                                 "sr=\033M:"
                                 "al=\033[L:"
                                 "dl=\033[M:"
                                 "ic=\033[@:"
                                 "dc=\033[P:"
                                 "md=\033[1m:"
                                 "me=\033[0m:"
                                 "so=\033[7m:"
                                 "se=\033[27m:"
                                 "us=\033[4m:"
                                 "ue=\033[24m:"
                                 "mb=\033[5m:"
                                 "bl=\033[5m:"
                                 "vb=\033[?5h\033[?5l:"
                                 "ta=\t:"
                                 "bt=\033[Z:"
                                 "ku=\033[A:kd=\033[B:kr=\033[C:kl=\033[D:"
                                 "kh=\033[H:kH=\033[F:"
                                 "k1=\033OP:k2=\033OQ:k3=\033OR:k4=\033OS:"
                                 "kP=\033[5~:kN=\033[6~:";

static const char dumb_entry[] = "co#80:li#24:";

/* Termcap's contract gives the caller a BUFSIZ buffer for the entry. */
#define ENTRY_CAPACITY 1024
#define CAPABILITY_CAPACITY 128

static char current_entry[ENTRY_CAPACITY];
static char decoded[CAPABILITY_CAPACITY];
static char coordinates[CAPABILITY_CAPACITY];

static const char* select_entry(const char* terminal) {
    if (terminal == NULL || terminal[0] == '\0')
        return ansi_entry;

    if (strcmp(terminal, "dumb") == 0 || strcmp(terminal, "unknown") == 0)
        return dumb_entry;

    return ansi_entry;
}

int tgetent(char* buffer, const char* terminal) {
    const char* entry = select_entry(terminal);

    const size_t length = strlen(entry);
    const size_t copied = length < ENTRY_CAPACITY - 1 ? length : ENTRY_CAPACITY - 1;

    memcpy(current_entry, entry, copied);

    current_entry[copied] = '\0';

    if (buffer != NULL)
        memcpy(buffer, current_entry, copied + 1);

    return 1;
}

/* The entry member whose two-character name is `name`, or NULL. */
static const char* find_member(const char* name) {
    const char* cursor = current_entry;

    while (*cursor != '\0') {
        const char* start = cursor;

        while (*cursor != '\0' && *cursor != ':') {
            ++cursor;
        }

        if (cursor - start >= 2 && start[0] == name[0] && start[1] == name[1]) {
            const char after = start[2];

            if (after == '\0' || after == ':' || after == '=' || after == '#')
                return start;
        }

        if (*cursor == ':')
            ++cursor;
    }

    return NULL;
}

static int hex_value(char digit) {
    if (digit >= '0' && digit <= '9')
        return digit - '0';

    if (digit >= 'a' && digit <= 'f')
        return digit - 'a' + 10;

    if (digit >= 'A' && digit <= 'F')
        return digit - 'A' + 10;

    return -1;
}

/* Decode a termcap string value into `out`. */
static size_t decode(const char* value, char* out, size_t capacity) {
    size_t used = 0;

    while (*value != '\0' && *value != ':' && used + 1 < capacity) {
        if (*value == '^' && value[1] != '\0') {
            out[used++] = (char) (value[1] == '?' ? 0x7f : (value[1] & 0x1f));
            value += 2;

            continue;
        }

        if (*value == '\\' && value[1] != '\0') {
            ++value;

            switch (*value) {
            case 'E':
            case 'e':
                out[used++] = 0x1b;

                break;
            case 'n':
                out[used++] = '\n';

                break;
            case 'r':
                out[used++] = '\r';

                break;
            case 't':
                out[used++] = '\t';

                break;
            case 'b':
                out[used++] = '\b';

                break;
            case 'f':
                out[used++] = '\f';

                break;
            case 's':
                out[used++] = ' ';

                break;
            case '\\':
            case ':':
            case '^':
                out[used++] = *value;

                break;
            case '0':
            case '1':
            case '2':
            case '3': {
                unsigned number = 0;
                size_t   digits = 0;

                while (digits < 3 && value[digits] >= '0' && value[digits] <= '7') {
                    number = number * 8 + (unsigned) (value[digits] - '0');

                    ++digits;
                }

                out[used++] = (char) (number & 0xff);
                value += digits - 1;

                break;
            }
            default: {
                const int high = hex_value(value[0]);
                const int low  = value[1] != '\0' ? hex_value(value[1]) : -1;

                if (high >= 0 && low >= 0) {
                    out[used++] = (char) (high * 16 + low);

                    ++value;
                }
                else {
                    out[used++] = *value;
                }

                break;
            }
            }

            ++value;

            continue;
        }

        out[used++] = *value++;
    }

    out[used] = '\0';

    return used;
}

char* tgetstr(const char* capability, char** area) {
    if (capability == NULL || capability[0] == '\0' || capability[1] == '\0')
        return NULL;

    const char* member = find_member(capability);

    if (member == NULL || member[2] != '=')
        return NULL;

    const size_t length = decode(member + 3, decoded, sizeof decoded);

    if (area != NULL && *area != NULL) {
        memcpy(*area, decoded, length + 1);

        *area += length + 1;
    }

    return decoded;
}

int tgetflag(const char* capability) {
    if (capability == NULL || capability[0] == '\0' || capability[1] == '\0' ||
        capability[2] != '\0')
        return 0;

    const char* member = find_member(capability);

    return member != NULL && (member[2] == '\0' || member[2] == ':') ? 1 : 0;
}

int tgetnum(const char* capability) {
    if (capability == NULL || capability[0] == '\0' || capability[1] == '\0')
        return -1;

    const char* member = find_member(capability);

    if (member == NULL || member[2] != '#')
        return -1;

    int value = 0;

    for (const char* digit = member + 3; *digit >= '0' && *digit <= '9'; ++digit) {
        value = value * 10 + (*digit - '0');
    }

    return value;
}

char* tgoto(const char* capability, int column, int row) {
    size_t   used     = 0;
    unsigned position = 0;

    if (capability == NULL)
        return coordinates;

    for (const char* cursor = capability;
         *cursor != '\0' && used + 8 < sizeof coordinates; ++cursor) {
        if (*cursor != '%') {
            coordinates[used++] = *cursor;

            continue;
        }

        ++cursor;

        if (*cursor == 'i') {
            ++column;
            ++row;

            continue;
        }

        if (*cursor == 'r') {
            const int swap = column;

            column = row;
            row    = swap;

            continue;
        }

        int value         = 0;
        int padding       = 0;
        int add_character = 0;

        if (*cursor == '%') {
            coordinates[used++] = '%';

            continue;
        }

        if (*cursor == 'd' || *cursor == '2' || *cursor == '3') {
            /* termcap fills the numeric holes with the column first. */
            value   = position++ == 0 ? column : row;
            padding = *cursor == 'd' ? 0 : (*cursor == '2' ? 2 : 3);
        }
        else if (*cursor == '.') {
            coordinates[used++] = (char) column;

            continue;
        }
        else if (*cursor == '+') {
            ++cursor;

            add_character = *cursor;
            value         = column;
        }
        else {
            coordinates[used++] = '%';
            coordinates[used++] = *cursor;

            continue;
        }

        char   digits[8];
        size_t count = 0;

        if (add_character != 0)
            value += add_character;

        if (value < 0)
            value = 0;

        do {
            digits[count++] = (char) ('0' + value % 10);
            value /= 10;
        } while (value != 0 && count < sizeof digits);

        while (count < (size_t) padding) {
            digits[count++] = '0';
        }

        while (count > 0) {
            coordinates[used++] = digits[--count];
        }
    }

    coordinates[used] = '\0';

    return coordinates;
}

int tputs(const char* string, int count, int (*putc_fn)(int)) {
    (void) count;

    if (string == NULL || putc_fn == NULL)
        return -1;

    while (*string != '\0') {
        /* Skip padding indications such as $<10>. */
        if (string[0] == '$' && string[1] == '<') {
            const char* close = string + 2;

            while (*close != '\0' && *close != '>') {
                ++close;
            }

            string = *close == '>' ? close + 1 : close;

            continue;
        }

        putc_fn((unsigned char) *string++);
    }

    return 0;
}
