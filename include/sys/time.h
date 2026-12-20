#pragma once

#include <sys/types.h>

#include <time.h>

/* tv_sec is time_t (64-bit on every target) so the Y2038-safe form fits; on
 * ILP32 the struct is 12 bytes on i386 (4-byte alignment) and 16 bytes on
 * armv7/mips/sparc/riscv32/ppc32 (8-byte alignment).  The kernel ABI uses
 * astia_timeval (two int64 fields) and libc converts at the syscall edge. */
#ifndef __timeval_defined
#define __timeval_defined 1
struct timeval {
    time_t      tv_sec;
    suseconds_t tv_usec;
};
#endif

struct timezone {
    int tz_minuteswest;
    int tz_dsttime;
};

#define timerclear(tvp) ((tvp)->tv_sec = (tvp)->tv_usec = 0)
#define timerisset(tvp) ((tvp)->tv_sec != 0 || (tvp)->tv_usec != 0)
#define timercmp(a, b, CMP)                                        \
    (((a)->tv_sec == (b)->tv_sec) ? ((a)->tv_usec CMP(b)->tv_usec) \
                                  : ((a)->tv_sec CMP(b)->tv_sec))

struct itimerval {
    struct timeval it_interval;
    struct timeval it_value;
};

#define ITIMER_REAL 0
#define ITIMER_VIRTUAL 1
#define ITIMER_PROF 2

#ifdef __cplusplus
extern "C" {
#endif

int gettimeofday(struct timeval* value, struct timezone* timezone);
int settimeofday(const struct timeval* value, const struct timezone* timezone);
int utimes(const char* path, const struct timeval times[2]);
int futimes(int fd, const struct timeval times[2]);
int lutimes(const char* path, const struct timeval times[2]);
int futimesat(int dirfd, const char* path, const struct timeval times[2]);
int getitimer(int which, struct itimerval* value);
int setitimer(int which, const struct itimerval* value, struct itimerval* old_value);

#include <sys/select.h>

#ifdef __cplusplus
}
#endif
