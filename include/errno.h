#pragma once

/*
 * astia libc — <errno.h>
 *
 * The codes are the userspace ABI's (<astia/api/errno.h>), a superset of
 * the three ISO C requires here: EDOM, EILSEQ, ERANGE.
 *
 * errno is thread-local from day one, exactly as the standard defines it
 * ("a macro that expands to a thread-local object").  Retrofitting this
 * after code has cached `&errno` or assumed a shared value is the classic
 * multithreading bug, so there is nothing to retrofit: one `_Thread_local`
 * int per thread, zero-initialized for free in .tbss.  When threads land,
 * the astia CRT must materialize PT_TLS for each thread's block and point
 * the thread register at it — making that a hard requirement of the
 * runtime is the point of doing it now.  Same story as any other TLS in
 * the process: errno is not special, it is just the one everybody reads.
 *
 * It is a macro (allowed, and common) rather than a bare object, which
 * also keeps it from colliding with a host libc's errno in the test
 * binaries — ours lives under a reserved name.
 */

#include <astia/api/errno.h>

/* Keep the enum names visible to the preprocessor: libstdc++ and other
 * POSIX code guard members with #ifdef E..., which an enum alone cannot
 * satisfy. */
#ifndef EPERM
#define EPERM EPERM
#endif
#ifndef ENOENT
#define ENOENT ENOENT
#endif
#ifndef ESRCH
#define ESRCH ESRCH
#endif
#ifndef EINTR
#define EINTR EINTR
#endif
#ifndef EIO
#define EIO EIO
#endif
#ifndef ENXIO
#define ENXIO ENXIO
#endif
#ifndef E2BIG
#define E2BIG E2BIG
#endif
#ifndef ENOEXEC
#define ENOEXEC ENOEXEC
#endif
#ifndef EBADF
#define EBADF EBADF
#endif
#ifndef ECHILD
#define ECHILD ECHILD
#endif
#ifndef EAGAIN
#define EAGAIN EAGAIN
#endif
#ifndef ENOMEM
#define ENOMEM ENOMEM
#endif
#ifndef EACCES
#define EACCES EACCES
#endif
#ifndef EFAULT
#define EFAULT EFAULT
#endif
/* Linux compatibility: nothing in Astia returns it, but portable code
   names it when classifying a descriptor.  Value matches Linux and
   <astia/api/errno.h>; a plain number (not the usual ENOTBLK self-reference)
   because some portable code tests it where the ABI enum is not in scope. */
#ifndef ENOTBLK
#define ENOTBLK 15
#endif
#ifndef EBUSY
#define EBUSY EBUSY
#endif
#ifndef EEXIST
#define EEXIST EEXIST
#endif
#ifndef EXDEV
#define EXDEV EXDEV
#endif
#ifndef ENODEV
#define ENODEV ENODEV
#endif
#ifndef ENOTDIR
#define ENOTDIR ENOTDIR
#endif
#ifndef EISDIR
#define EISDIR EISDIR
#endif
#ifndef EINVAL
#define EINVAL EINVAL
#endif
#ifndef ENFILE
#define ENFILE ENFILE
#endif
#ifndef EMFILE
#define EMFILE EMFILE
#endif
#ifndef ENOTTY
#define ENOTTY ENOTTY
#endif
#ifndef EFBIG
#define EFBIG EFBIG
#endif
#ifndef ENOSPC
#define ENOSPC ENOSPC
#endif
#ifndef ESPIPE
#define ESPIPE ESPIPE
#endif
#ifndef EROFS
#define EROFS EROFS
#endif
#ifndef EMLINK
#define EMLINK EMLINK
#endif
#ifndef EPIPE
#define EPIPE EPIPE
#endif
#ifndef EDOM
#define EDOM EDOM
#endif
#ifndef ERANGE
#define ERANGE ERANGE
#endif
#ifndef EDEADLK
#define EDEADLK EDEADLK
#endif
#ifndef ENAMETOOLONG
#define ENAMETOOLONG ENAMETOOLONG
#endif
#ifndef ENOSYS
#define ENOSYS ENOSYS
#endif
#ifndef ENOTSOCK
#define ENOTSOCK ENOTSOCK
#endif
#ifndef EPROTOTYPE
#define EPROTOTYPE EPROTOTYPE
#endif
#ifndef ENOPROTOOPT
#define ENOPROTOOPT ENOPROTOOPT
#endif
#ifndef EPROTONOSUPPORT
#define EPROTONOSUPPORT EPROTONOSUPPORT
#endif
#ifndef EPFNOSUPPORT
#define EPFNOSUPPORT EPFNOSUPPORT
#endif
#ifndef ENOTEMPTY
#define ENOTEMPTY ENOTEMPTY
#endif
#ifndef ELOOP
#define ELOOP ELOOP
#endif
#ifndef EOVERFLOW
#define EOVERFLOW EOVERFLOW
#endif
#ifndef EADDRINUSE
#define EADDRINUSE EADDRINUSE
#endif
#ifndef ENETUNREACH
#define ENETUNREACH ENETUNREACH
#endif
#ifndef ENOTCONN
#define ENOTCONN ENOTCONN
#endif
#ifndef EISCONN
#define EISCONN EISCONN
#endif
#ifndef ECONNABORTED
#define ECONNABORTED ECONNABORTED
#endif
#ifndef ECONNRESET
#define ECONNRESET ECONNRESET
#endif
#ifndef ECONNREFUSED
#define ECONNREFUSED ECONNREFUSED
#endif
#ifndef EAFNOSUPPORT
#define EAFNOSUPPORT EAFNOSUPPORT
#endif
#ifndef EILSEQ
#define EILSEQ EILSEQ
#endif
#ifndef ENOTSUP
#define ENOTSUP ENOTSUP
#endif
#ifndef ETIMEDOUT
#define ETIMEDOUT ETIMEDOUT
#endif
#ifndef EINPROGRESS
#define EINPROGRESS EINPROGRESS
#endif
#ifndef EALREADY
#define EALREADY EALREADY
#endif
#ifndef ECANCELED
#define ECANCELED ECANCELED
#endif

/* POSIX network/IPC error names used by libstdc++ and C++ <system_error>;
 * the kernel ABI does not surface them yet, so give them stable local values. */
#ifndef EADDRNOTAVAIL
#define EADDRNOTAVAIL 200
#endif
#ifndef EBADMSG
#define EBADMSG 201
#endif
#ifndef EDESTADDRREQ
#define EDESTADDRREQ 202
#endif
#ifndef EHOSTUNREACH
#define EHOSTUNREACH 203
#endif
#ifndef EIDRM
#define EIDRM 204
#endif
#ifndef EMSGSIZE
#define EMSGSIZE 205
#endif
#ifndef ENETDOWN
#define ENETDOWN 206
#endif
#ifndef ENETRESET
#define ENETRESET 207
#endif
#ifndef ENOBUFS
#define ENOBUFS 208
#endif
#ifndef ENODATA
#define ENODATA 209
#endif
#ifndef ENOLCK
#define ENOLCK 37
#endif
#ifndef ENOLINK
#define ENOLINK 211
#endif
#ifndef ENOMSG
#define ENOMSG 212
#endif
#ifndef ENOSR
#define ENOSR 213
#endif
#ifndef ENOSTR
#define ENOSTR 214
#endif
#ifndef ENOTRECOVERABLE
#define ENOTRECOVERABLE 215
#endif
#ifndef EOWNERDEAD
#define EOWNERDEAD 216
#endif
#ifndef EPROTO
#define EPROTO 217
#endif
#ifndef ETIME
#define ETIME 218
#endif
#ifndef ETXTBSY
#define ETXTBSY 219
#endif

#ifdef __cplusplus
extern "C" {
#if __cplusplus >= 201103L
extern thread_local int __astia_errno;
#else
extern int __astia_errno; /* pre-C++11: no thread_local; best effort */
#endif
#else
extern _Thread_local int __astia_errno;
#endif

#ifdef __cplusplus
} /* extern "C" */
#endif

#define errno (__astia_errno)
