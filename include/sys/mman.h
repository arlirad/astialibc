/*
 * mmap(2)/munmap(2) over the astia direct syscalls.  The values
 * mirror the kernel ABI in <astia/api/syscalls.h> (Linux numbering).
 */
#ifndef ASTIA_LIBC_SYS_MMAN_H
#define ASTIA_LIBC_SYS_MMAN_H

#include <sys/types.h>

#include <stddef.h>

/* Protection bits (ABI word). */
#define PROT_NONE 0x0
#define PROT_READ 0x1
#define PROT_WRITE 0x2
#define PROT_EXEC 0x4

/* Mapping flags (ABI word). */
#define MAP_SHARED 0x01
#define MAP_PRIVATE 0x02
#define MAP_FIXED 0x10
#define MAP_ANONYMOUS 0x20
#define MAP_NORESERVE 0x4000
#define MAP_STACK 0x20000

#define MADV_NORMAL 0
#define MADV_RANDOM 1
#define MADV_SEQUENTIAL 2
#define MADV_WILLNEED 3
#define MADV_DONTNEED 4
#define MADV_FREE 8

#define MS_ASYNC 0x01
#define MS_INVALIDATE 0x02
#define MS_SYNC 0x04

#define MAP_FAILED ((void*) -1)

#ifdef __cplusplus
extern "C" {
#endif

void* mmap(void* addr, size_t len, int prot, int flags, int fd, long off);
int   munmap(void* addr, size_t len);
int   mprotect(void* addr, size_t len, int prot);
int   msync(void* addr, size_t len, int flags);
int   madvise(void* addr, size_t len, int advice);
int   posix_madvise(void* addr, size_t len, int advice);
int   shm_open(const char* name, int oflag, mode_t mode);
int   shm_unlink(const char* name);

/* Memory locking.  Astia does not swap, but the kernel still validates the
 * range (page rounding, unmapped holes, RLIMIT_MEMLOCK) and the mlockall
 * flags, so these calls report ENOMEM/EINVAL like POSIX requires. */
#ifndef MCL_CURRENT
#define MCL_CURRENT 1
#endif
#ifndef MCL_FUTURE
#define MCL_FUTURE 2
#endif
#ifndef MCL_ONFAULT
#define MCL_ONFAULT 4
#endif

int mlock(const void* address, size_t length);
int mlockall(int flags);
int munlock(const void* address, size_t length);
int munlockall(void);

#ifdef __cplusplus
}
#endif

#endif /* ASTIA_LIBC_SYS_MMAN_H */
