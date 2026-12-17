#pragma once

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#define NAME_MAX 255
#define HOST_NAME_MAX 255
/* UTF-8 never needs more than four bytes per wide character. */
#define MB_LEN_MAX 4
#define CHARCLASS_NAME_MAX 14
#define RE_DUP_MAX 255
/* Mirrors ASTIA_IOV_MAX in <astia/api/aio.h>: the kernel refuses a
   readv/writev list past this many entries whole with EINVAL. */
#define IOV_MAX 128
#define ARG_MAX 131072
#define OPEN_MAX 64
#define LONG_MAX 0x7fffffffffffffffL
#define LONG_MIN (-LONG_MAX - 1L)
#define ULONG_MAX 0xffffffffffffffffUL
#define SSIZE_MAX 0x7fffffffffffffffL
#define LLONG_MAX 0x7fffffffffffffffLL
#define LLONG_MIN (-LLONG_MAX - 1LL)
#define ULLONG_MAX 0xffffffffffffffffULL
#define CHAR_BIT 8
#define INT_MAX 0x7fffffff
#define INT_MIN (-INT_MAX - 1)
#define UINT_MAX 0xffffffffU
#ifndef PTHREAD_STACK_MIN
#define PTHREAD_STACK_MIN (16 * 1024)
#endif

/* POSIX minima.  Each is bounded by the real Astia limit above it. */
#define _POSIX_ARG_MAX ARG_MAX
#define _POSIX_OPEN_MAX OPEN_MAX
#define _POSIX_NAME_MAX 14
#define _POSIX_PATH_MAX 256
#define _POSIX_PIPE_BUF 512
#define _POSIX_CHILD_MAX 25
#define _POSIX_NGROUPS_MAX 8
#define _POSIX_LINK_MAX 8
#define _POSIX_MAX_CANON 255
#define _POSIX_MAX_INPUT 255
#define _POSIX_SSIZE_MAX 32767
#define _POSIX_STREAM_MAX 8
#define _POSIX_TZNAME_MAX 6
#define _POSIX_CLOCKRES_MIN 20000000
#define _POSIX_SEM_VALUE_MAX 32767
#define _POSIX_SIGQUEUE_MAX 32
#define _POSIX_VERSION 200809L
#define _POSIX2_VERSION 200809L
#define _XOPEN_VERSION 700
