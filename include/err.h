#pragma once

/*
 * err.h - BSD-style error reporting.
 *
 * The message goes to stderr, prefixed by __progname (a weak symbol the
 * program may override).  err()/warn() append ": <errno string>"; the x
 * variants do not.  err() and errx() exit with the given status.
 */

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

void warn(const char* format, ...) __attribute__((format(printf, 1, 2)));
void warnx(const char* format, ...) __attribute__((format(printf, 1, 2)));
void vwarn(const char* format, va_list ap);
void vwarnx(const char* format, va_list ap);

__attribute__((noreturn)) void err(int status, const char* format, ...)
    __attribute__((format(printf, 2, 3)));
__attribute__((noreturn)) void errx(int status, const char* format, ...)
    __attribute__((format(printf, 2, 3)));
__attribute__((noreturn)) void verr(int status, const char* format, va_list ap);
__attribute__((noreturn)) void verrx(int status, const char* format, va_list ap);

#ifdef __cplusplus
}
#endif
