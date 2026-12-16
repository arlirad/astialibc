#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

ssize_t getdelim(char** lineptr, size_t* n, int delimiter, FILE* stream) {
    if (lineptr == NULL || n == NULL || stream == NULL) {
        errno = EINVAL;

        return -1;
    }

    char* line = *lineptr;

    size_t capacity = *n;
    size_t length   = 0;

    if (line == NULL || capacity == 0) {
        capacity = 120;
        line     = malloc(capacity);

        if (line == NULL) {
            errno = ENOMEM;

            return -1;
        }
    }

    int ch = EOF;

    while ((ch = fgetc(stream)) != EOF) {
        if (length + 1 >= capacity) {
            size_t grown_capacity = capacity * 2;

            char* grown = realloc(line, grown_capacity);

            if (grown == NULL) {
                *lineptr = line;
                *n       = capacity;

                errno = ENOMEM;

                return -1;
            }

            line     = grown;
            capacity = grown_capacity;
        }

        line[length++] = (char) ch;

        if (ch == delimiter)
            break;
    }

    if (length == 0 && ch == EOF) {
        *lineptr = line;
        *n       = capacity;

        return -1;
    }

    line[length] = '\0';
    *lineptr     = line;
    *n           = capacity;

    return (ssize_t) length;
}

ssize_t getline(char** lineptr, size_t* n, FILE* stream) {
    return getdelim(lineptr, n, '\n', stream);
}
