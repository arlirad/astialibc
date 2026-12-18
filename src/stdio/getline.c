#include <stdio.h>
#include <stdlib.h>

/* POSIX getline/getdelim: read up to and including the delimiter, growing the
 * caller's buffer on demand.  The buffer and its capacity stay published
 * through lineptr/n even on failure, so a caller can reuse or free them. */

ssize_t getdelim(char** restrict lineptr, size_t* restrict n, int delimiter,
                 FILE* restrict stream) {
    if (lineptr == NULL || n == NULL || stream == NULL)
        return -1;

    char*  line = *lineptr;

    size_t cap  = *n;
    size_t used = 0;

    for (;;) {
        if (line == NULL || used + 1 >= cap) {
            const size_t grow = cap == 0 ? 120 : cap * 2;

            char*        next = realloc(line, grow);

            if (next == NULL)
                return -1;

            line     = next;
            cap      = grow;
            *lineptr = line;
            *n       = cap;
        }

        const int c = getc(stream);
        if (c == EOF) {
            if (used == 0)
                return -1;

            break;
        }

        line[used++] = (char) c;

        if (c == delimiter)
            break;
    }

    line[used] = '\0';

    return (ssize_t) used;
}

ssize_t getline(char** restrict lineptr, size_t* restrict n, FILE* restrict stream) {
    return getdelim(lineptr, n, '\n', stream);
}
