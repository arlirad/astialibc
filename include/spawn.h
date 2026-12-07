#pragma once

#include <sys/types.h>

#include <signal.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POSIX_SPAWN_RESETIDS 0x01
#define POSIX_SPAWN_SETPGROUP 0x02
#define POSIX_SPAWN_SETSIGDEF 0x04
#define POSIX_SPAWN_SETSIGMASK 0x08
#define POSIX_SPAWN_SETSCHEDPARAM 0x10
#define POSIX_SPAWN_SETSCHEDULER 0x20
#define POSIX_SPAWN_USEVFORK 0x40
#define POSIX_SPAWN_SETSID 0x80

#define POSIX_SPAWN_MAX_FILE_ACTIONS 16

enum posix_spawn_file_action_kind {
    posix_spawn_action_close = 1,
    posix_spawn_action_dup2,
    posix_spawn_action_open,
};

struct posix_spawn_file_action {
    int    kind;
    int    fd;
    int    newfd;
    int    flags;
    mode_t mode;
    char   path[1024];
};

typedef struct {
    unsigned                       count;
    struct posix_spawn_file_action actions[POSIX_SPAWN_MAX_FILE_ACTIONS];
} posix_spawn_file_actions_t;

typedef struct {
    int      flags;
    pid_t    pgroup;
    sigset_t sigmask;
    sigset_t sigdefault;
} posix_spawnattr_t;

int posix_spawn(pid_t* __restrict pid, const char* __restrict path,
                const posix_spawn_file_actions_t* __restrict file_actions,
                const posix_spawnattr_t* __restrict attr, char* const __restrict argv[],
                char* const __restrict envp[]);
int posix_spawnp(pid_t* __restrict pid, const char* __restrict file,
                 const posix_spawn_file_actions_t* __restrict file_actions,
                 const posix_spawnattr_t* __restrict attr, char* const __restrict argv[],
                 char* const __restrict envp[]);

int posix_spawn_file_actions_init(posix_spawn_file_actions_t* actions);
int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t* actions);
int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t* actions, int fd);
int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t* actions, int fd,
                                     int newfd);
int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t* actions, int fd,
                                     const char* path, int flags, mode_t mode);

int posix_spawnattr_init(posix_spawnattr_t* attr);
int posix_spawnattr_destroy(posix_spawnattr_t* attr);
int posix_spawnattr_getflags(const posix_spawnattr_t* __restrict attr,
                             short* __restrict flags);
int posix_spawnattr_setflags(posix_spawnattr_t* attr, short flags);
int posix_spawnattr_getpgroup(const posix_spawnattr_t* __restrict attr,
                              pid_t* __restrict pgroup);
int posix_spawnattr_setpgroup(posix_spawnattr_t* attr, pid_t pgroup);
int posix_spawnattr_getsigmask(const posix_spawnattr_t* __restrict attr,
                               sigset_t* __restrict sigmask);
int posix_spawnattr_setsigmask(posix_spawnattr_t* attr,
                               const sigset_t* __restrict sigmask);
int posix_spawnattr_getsigdefault(const posix_spawnattr_t* __restrict attr,
                                  sigset_t* __restrict sigdefault);
int posix_spawnattr_setsigdefault(posix_spawnattr_t* attr,
                                  const sigset_t* __restrict sigdefault);

#ifdef __cplusplus
}
#endif
