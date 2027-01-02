#include "internal/process_port.h"
#include <sys/syscall.h>
#include <sys/utsname.h>

#include <errno.h>
#include <stddef.h>

/* Raw host syscalls, not libc calls: this object lives in test
 * binaries that also contain this libc's getpid/waitpid/_Exit, so a
 * call by libc name could bind to our own definitions (or recurse
 * through the port).  Note glibc's syscall() wrapper itself normalizes
 * errors to -1 + errno, while the seam's contract is the ABI's
 * negated error code — host_trap() below converts.  Host errno is read
 * through __errno_location (like backend_host.c): <errno.h> on this
 * include path is *ours* and glibc never touches it. */
extern long syscall(long number, ...);
extern int* __errno_location(void); /* glibc's errno, without its header */
#define HOST_ERRNO (*__errno_location())

static long host_trap(long number, long a1, long a2, long a3, long a4) {
    long rc = syscall(number, a1, a2, a3, a4);

    if (rc == -1) /* none of these calls may legitimately return -1 */
        return -HOST_ERRNO;

    return rc;
}

void __astia_process_exit(int status) {
    (void) host_trap(SYS_exit, status, 0, 0, 0);
}

long __astia_process_getpid(void) {
    return host_trap(SYS_getpid, 0, 0, 0, 0);
}

long __astia_process_getppid(void) {
    return host_trap(SYS_getppid, 0, 0, 0, 0);
}

long __astia_process_gettid(void) {
    return host_trap(SYS_gettid, 0, 0, 0, 0);
}

long __astia_process_fchdir(int fd) {
    return host_trap(SYS_fchdir, fd, 0, 0, 0);
}

struct host_utsname {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
    char domainname[65];
};

_Static_assert(sizeof(struct host_utsname) == 390, "host utsname layout");

long __astia_process_uname(struct utsname* name) {
    struct host_utsname host;

    long rc;

    if (name == NULL)
        return -EFAULT;

    rc = syscall(SYS_uname, &host);

    if (rc == -1)
        return -HOST_ERRNO;

    __builtin_memset(name, 0, sizeof *name);

    for (size_t i = 0; i < sizeof name->sysname; ++i) {
        name->sysname[i] = host.sysname[i];
    }

    for (size_t i = 0; i < sizeof name->nodename; ++i) {
        name->nodename[i] = host.nodename[i];
    }

    for (size_t i = 0; i < sizeof name->release; ++i) {
        name->release[i] = host.release[i];
    }

    for (size_t i = 0; i < sizeof name->version; ++i) {
        name->version[i] = host.version[i];
    }

    for (size_t i = 0; i < sizeof name->machine; ++i) {
        name->machine[i] = host.machine[i];
    }

    return 0;
}

long __astia_process_getuid(void) {
    return host_trap(SYS_getuid, 0, 0, 0, 0);
}

long __astia_process_geteuid(void) {
    return host_trap(SYS_geteuid, 0, 0, 0, 0);
}

long __astia_process_getgid(void) {
    return host_trap(SYS_getgid, 0, 0, 0, 0);
}

long __astia_process_getegid(void) {
    return host_trap(SYS_getegid, 0, 0, 0, 0);
}

__attribute__((weak)) long __astia_process_getgroups(int count, unsigned int* groups) {
    return host_trap(SYS_getgroups, count, (long) groups, 0, 0);
}

__attribute__((weak)) long __astia_process_setgroups(int                 count,
                                                     const unsigned int* groups) {
    return host_trap(SYS_setgroups, count, (long) groups, 0, 0);
}

long __astia_process_getpgrp(void) {
    return host_trap(SYS_getpgrp, 0, 0, 0, 0);
}

long __astia_process_getpgid(int pid) {
    return host_trap(SYS_getpgid, pid, 0, 0, 0);
}

long __astia_process_setpgid(int pid, int process_group) {
    return host_trap(SYS_setpgid, pid, process_group, 0, 0);
}

__attribute__((weak)) long __astia_process_kill(int pid, int signal) {
    return host_trap(SYS_kill, pid, signal, 0, 0);
}

__attribute__((weak)) long __astia_process_thread_exists(unsigned long tid) {
    return host_trap(SYS_tgkill, host_trap(SYS_getpid, 0, 0, 0, 0), (long) tid, 0, 0);
}

__attribute__((weak)) long __astia_process_thread_kill(unsigned long tid, int signal) {
    return host_trap(SYS_tgkill, host_trap(SYS_getpid, 0, 0, 0, 0), (long) tid, signal,
                     0);
}

long __astia_process_yield(void) {
    return host_trap(SYS_sched_yield, 0, 0, 0, 0);
}

long __astia_process_getcpu(unsigned int* cpu, unsigned int* node) {
    return host_trap(SYS_getcpu, (long) cpu, (long) node, 0, 0);
}

long __astia_process_waitpid(int pid, int* status, int options) {
    return host_trap(SYS_wait4, pid, (long) status, options, 0);
}

/* spawnve needs to report an exec failure back to the parent.  This libc
 * now exports posix_spawn itself, so the host seam cannot borrow glibc's
 * implementation by name: run the fork/exec pair here instead, with a
 * close-on-exec pipe carrying the child's errno. */
#define HOST_O_CLOEXEC 02000000

long __astia_process_spawnve(const char* path, char* const argv[], char* const envp[]) {
    char* fallback_argv[] = {(char*) path, NULL};
    char* empty_env[]     = {NULL};

    int  fds[2];
    long rc;

    rc = host_trap(SYS_pipe2, (long) fds, HOST_O_CLOEXEC, 0, 0);
    if (rc < 0)
        return rc;

    rc = host_trap(SYS_fork, 0, 0, 0, 0);
    if (rc < 0) {
        host_trap(SYS_close, fds[0], 0, 0, 0);
        host_trap(SYS_close, fds[1], 0, 0, 0);

        return rc;
    }

    if (rc == 0) {
        long status;

        host_trap(SYS_close, fds[0], 0, 0, 0);

        status = host_trap(SYS_execve, (long) path,
                           (long) (argv == NULL ? fallback_argv : argv),
                           (long) (envp == NULL ? empty_env : envp), 0);

        int error = (int) -status;

        syscall(SYS_write, fds[1], &error, sizeof error);
        syscall(SYS_exit, 127);
    }

    host_trap(SYS_close, fds[1], 0, 0, 0);

    int  child_error = 0;
    long got =
        host_trap(SYS_read, fds[0], (long) &child_error, (long) sizeof child_error, 0);

    host_trap(SYS_close, fds[0], 0, 0, 0);

    if (got > 0) {
        int status;

        host_trap(SYS_wait4, rc, (long) &status, 0, 0);

        return child_error != 0 ? -child_error : -EIO;
    }

    return rc;
}

long __astia_process_execve(const char* path, char* const argv[], char* const envp[]) {
    return host_trap(SYS_execve, (long) path, (long) argv, (long) envp, 0);
}

long __astia_process_fork(void) {
    /* Raw host fork, not our fork(): by libc name it would bind to the
     * process.c wrapper above and recurse through this seam. */
    return host_trap(SYS_fork, 0, 0, 0, 0);
}

long __astia_process_sigaction(int signal, const astia_sigaction_t* action,
                               astia_sigaction_t* old_action) {
    (void) signal;
    (void) action;
    (void) old_action;

    return -ENOSYS;
}

long __astia_process_sigprocmask(int how, const astia_sigset_t* set,
                                 astia_sigset_t* old_set) {
    (void) how;
    (void) set;
    (void) old_set;

    return -ENOSYS;
}

__attribute__((weak)) long __astia_process_sigwait(const astia_sigset_t* set,
                                                   int*                  signal) {
    (void) set;
    (void) signal;

    return -ENOSYS;
}

__attribute__((weak)) long __astia_process_sigsuspend(const astia_sigset_t* mask) {
    (void) mask;

    return -ENOSYS;
}

__attribute__((weak)) long __astia_process_sigqueue(int pid, int signal,
                                                    astia_sigval_t value) {
    (void) pid;
    (void) signal;
    (void) value;

    return -ENOSYS;
}

/* The host kernel numbers signals one-based from bit 0 and has no idea
 * about Astia's split classic/realtime set: translate both ways. */
static unsigned long astia_host_signal_set(const astia_sigset_t* set) {
    unsigned long host = 0;

    if (set == NULL)
        return 0;

    for (int signal_number = 1; signal_number <= 31; ++signal_number) {
        if ((set->mask & ((uint32_t) 1 << signal_number)) != 0)
            host |= 1ul << (signal_number - 1);
    }

    for (int index = 0; index < ASTIA_SIGRT_COUNT; ++index) {
        if ((set->rt_mask & ((uint32_t) 1 << index)) != 0)
            host |= 1ul << (ASTIA_SIGRTMIN + index - 1);
    }

    return host;
}

static astia_sigset_t astia_signal_set_from_host(unsigned long host) {
    astia_sigset_t set = {0, 0};

    for (int signal_number = 1; signal_number <= 31; ++signal_number) {
        if ((host & (1ul << (signal_number - 1))) != 0)
            set.mask |= (uint32_t) 1 << signal_number;
    }

    for (int index = 0; index < ASTIA_SIGRT_COUNT; ++index) {
        if ((host & (1ul << (ASTIA_SIGRTMIN + index - 1))) != 0)
            set.rt_mask |= (uint32_t) 1 << index;
    }

    return set;
}

long __astia_process_sigpending(astia_sigset_t* set) {
    unsigned long host_set = 0;
    long          rc       = syscall(SYS_rt_sigpending, &host_set, sizeof host_set);

    if (rc == -1)
        return -HOST_ERRNO;

    if (set != NULL)
        *set = astia_signal_set_from_host(host_set);

    return rc;
}

long __astia_process_sigtimedwait(const astia_sigset_t* set, astia_siginfo_t* info,
                                  const void* timeout) {
    unsigned long host_set = astia_host_signal_set(set);

    struct {
        int          signo;
        int          errno_value;
        int          code;
        int          pid;
        unsigned int uid;
        int          status;
    } host_info;

    long rc = syscall(SYS_rt_sigtimedwait, &host_set, info == NULL ? NULL : &host_info,
                      timeout, sizeof host_set);

    if (rc == -1)
        return -HOST_ERRNO;

    if (info != NULL) {
        info->signo       = host_info.signo;
        info->errno_value = host_info.errno_value;
        info->code        = host_info.code;
        info->pid         = host_info.pid;
        info->uid         = host_info.uid;
        info->status      = host_info.status;
        info->value       = (astia_sigval_t){0};
    }

    return rc;
}
