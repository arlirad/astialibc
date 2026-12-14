#include <err.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The BSD interfaces prefix every message with the program name.  Astia's
   startup code does not carry argv[0] into the library, so a program that
   cares sets this weak symbol itself; the default keeps the field non-empty. */
__attribute__((weak)) const char* __progname = "astia";

static void print_prefix(void) {
    if (__progname != NULL && __progname[0] != '\0')
        fprintf(stderr, "%s: ", __progname);
}

static void report(const char* format, va_list ap, int with_errno) {
    const int saved = errno;

    print_prefix();

    if (format != NULL) {
        vfprintf(stderr, format, ap);

        if (with_errno)
            fputs(": ", stderr);
    }

    if (with_errno)
        fputs(strerror(saved), stderr);

    fputc('\n', stderr);
    fflush(stderr);
}

void vwarnx(const char* format, va_list ap) {
    report(format, ap, 0);
}

void vwarn(const char* format, va_list ap) {
    report(format, ap, 1);
}

void warnx(const char* format, ...) {
    va_list ap;

    va_start(ap, format);
    vwarnx(format, ap);
    va_end(ap);
}

void warn(const char* format, ...) {
    va_list ap;

    va_start(ap, format);
    vwarn(format, ap);
    va_end(ap);
}

void verrx(int status, const char* format, va_list ap) {
    vwarnx(format, ap);
    exit(status);
}

void verr(int status, const char* format, va_list ap) {
    vwarn(format, ap);
    exit(status);
}

void errx(int status, const char* format, ...) {
    va_list ap;

    va_start(ap, format);
    verrx(status, format, ap);
    va_end(ap);
}

void err(int status, const char* format, ...) {
    va_list ap;

    va_start(ap, format);
    verr(status, format, ap);
    va_end(ap);
}
