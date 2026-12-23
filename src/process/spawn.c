#include <sys/wait.h>

#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int spawn_error(int error) {
    if (error < 0)
        return errno != 0 ? errno : -error;

    return 0;
}

static int apply_file_actions(const posix_spawn_file_actions_t* actions) {
    if (actions == NULL)
        return 0;

    for (unsigned index = 0; index < actions->count; ++index) {
        const struct posix_spawn_file_action* action = &actions->actions[index];

        switch (action->kind) {
        case posix_spawn_action_close:
            if (close(action->fd) != 0)
                return errno == EBADF ? 0 : errno;

            break;
        case posix_spawn_action_dup2:
            if (dup2(action->fd, action->newfd) < 0)
                return errno;

            break;
        case posix_spawn_action_open: {
            int fd = open(action->path, action->flags, action->mode);
            if (fd < 0)
                return errno;

            if (fd != action->fd) {
                if (dup2(fd, action->fd) < 0) {
                    int error = errno;

                    close(fd);

                    return error;
                }

                close(fd);
            }

            break;
        }
        default:
            return EINVAL;
        }
    }

    return 0;
}

static int apply_attributes(const posix_spawnattr_t* attr) {
    if (attr == NULL)
        return 0;

    if ((attr->flags & POSIX_SPAWN_RESETIDS) != 0 &&
        (setgid(getgid()) != 0 || setuid(getuid()) != 0))
        return errno;

    if ((attr->flags & POSIX_SPAWN_SETPGROUP) != 0 && setpgid(0, attr->pgroup) != 0)
        return errno;

    if ((attr->flags & POSIX_SPAWN_SETSID) != 0 && setsid() < 0)
        return errno;

    if ((attr->flags & POSIX_SPAWN_SETSIGMASK) != 0 &&
        sigprocmask(SIG_SETMASK, &attr->sigmask, NULL) != 0)
        return errno;

    if ((attr->flags & POSIX_SPAWN_SETSIGDEF) != 0) {
        for (int signal_number = 1; signal_number < NSIG; ++signal_number) {
            struct sigaction action;

            if (sigismember(&attr->sigdefault, signal_number) != 1)
                continue;

            memset(&action, 0, sizeof action);

            action.sa_handler = SIG_DFL;

            (void) sigemptyset(&action.sa_mask);

            if (sigaction(signal_number, &action, NULL) != 0)
                return errno;
        }
    }

    return 0;
}

static int spawn_with_actions(pid_t* pid, const char* path,
                              const posix_spawn_file_actions_t* actions,
                              const posix_spawnattr_t* attr, char* const argv[],
                              char* const envp[]) {
    int error_pipe[2];

    if (pipe(error_pipe) != 0)
        return errno;

    (void) fcntl(error_pipe[1], F_SETFD, FD_CLOEXEC);

    pid_t child = fork();
    if (child < 0) {
        int error = errno;

        close(error_pipe[0]);
        close(error_pipe[1]);

        return error;
    }

    if (child == 0) {
        close(error_pipe[0]);

        int error = apply_attributes(attr);
        if (error == 0)
            error = apply_file_actions(actions);

        if (error == 0)
            execve(path, argv, envp != NULL ? envp : environ);

        error = error != 0 ? error : errno;

        (void) write(error_pipe[1], &error, sizeof error);

        _exit(127);
    }

    close(error_pipe[1]);

    int     child_error = 0;
    ssize_t got         = read(error_pipe[0], &child_error, sizeof child_error);

    close(error_pipe[0]);

    if (got > 0) {
        int status = 0;

        (void) waitpid(child, &status, 0);

        return child_error != 0 ? child_error : EIO;
    }

    if (pid != NULL)
        *pid = child;

    return 0;
}

int posix_spawn(pid_t* restrict pid, const char* restrict path,
                const posix_spawn_file_actions_t* restrict file_actions,
                const posix_spawnattr_t* restrict attr, char* const restrict argv[],
                char* const restrict envp[]) {
    if (path == NULL || argv == NULL)
        return EINVAL;

    if ((file_actions != NULL && file_actions->count != 0) ||
        (attr != NULL && attr->flags != 0))
        return spawn_with_actions(pid, path, file_actions, attr, argv, envp);

    pid_t child = spawnve(path, argv, envp);
    if (child < 0)
        return spawn_error(-1);

    if (pid != NULL)
        *pid = child;

    return 0;
}

int posix_spawnp(pid_t* restrict pid, const char* restrict file,
                 const posix_spawn_file_actions_t* restrict file_actions,
                 const posix_spawnattr_t* restrict attr, char* const restrict argv[],
                 char* const restrict envp[]) {
    if (file == NULL)
        return EINVAL;

    if (strchr(file, '/') != NULL)
        return posix_spawn(pid, file, file_actions, attr, argv, envp);

    const char* search = getenv("PATH");
    if (search == NULL)
        search = "/bin:/usr/bin:/sbin:/usr/sbin";

    int last_error = ENOENT;

    while (*search != '\0') {
        const char* end = strchr(search, ':');

        size_t length = end != NULL ? (size_t) (end - search) : strlen(search);

        char path[1024];

        if (length + 1 + strlen(file) + 1 <= sizeof path) {
            memcpy(path, search, length);

            if (length != 0 && search[length - 1] != '/')
                path[length++] = '/';

            strcpy(path + length, file);

            int result = posix_spawn(pid, path, file_actions, attr, argv, envp);
            if (result == 0)
                return 0;

            last_error = result;
        }

        if (end == NULL)
            break;

        search = end + 1;
    }

    return last_error;
}

int posix_spawn_file_actions_init(posix_spawn_file_actions_t* actions) {
    if (actions == NULL)
        return EINVAL;

    memset(actions, 0, sizeof *actions);

    return 0;
}

int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t* actions) {
    if (actions == NULL)
        return EINVAL;

    memset(actions, 0, sizeof *actions);

    return 0;
}

static struct posix_spawn_file_action*
append_action(posix_spawn_file_actions_t* actions) {
    if (actions == NULL || actions->count >= POSIX_SPAWN_MAX_FILE_ACTIONS)
        return NULL;

    struct posix_spawn_file_action* action = &actions->actions[actions->count++];

    memset(action, 0, sizeof *action);

    return action;
}

int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t* actions, int fd) {
    struct posix_spawn_file_action* action = append_action(actions);
    if (action == NULL)
        return EINVAL;

    action->kind = posix_spawn_action_close;
    action->fd   = fd;

    return 0;
}

int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t* actions, int fd,
                                     int newfd) {
    struct posix_spawn_file_action* action = append_action(actions);
    if (action == NULL)
        return EINVAL;

    action->kind  = posix_spawn_action_dup2;
    action->fd    = fd;
    action->newfd = newfd;

    return 0;
}

int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t* actions, int fd,
                                     const char* path, int flags, mode_t mode) {
    if (path == NULL || strlen(path) >= sizeof actions->actions[0].path)
        return ENAMETOOLONG;

    struct posix_spawn_file_action* action = append_action(actions);
    if (action == NULL)
        return EINVAL;

    action->kind  = posix_spawn_action_open;
    action->fd    = fd;
    action->flags = flags;
    action->mode  = mode;

    strcpy(action->path, path);

    return 0;
}

int posix_spawnattr_init(posix_spawnattr_t* attr) {
    if (attr == NULL)
        return EINVAL;

    memset(attr, 0, sizeof *attr);

    return 0;
}

int posix_spawnattr_destroy(posix_spawnattr_t* attr) {
    if (attr == NULL)
        return EINVAL;

    memset(attr, 0, sizeof *attr);

    return 0;
}

int posix_spawnattr_getflags(const posix_spawnattr_t* restrict attr,
                             short* restrict flags) {
    if (attr == NULL || flags == NULL)
        return EINVAL;

    *flags = (short) attr->flags;

    return 0;
}

int posix_spawnattr_setflags(posix_spawnattr_t* attr, short flags) {
    if (attr == NULL)
        return EINVAL;

    attr->flags = flags;

    return 0;
}

int posix_spawnattr_getpgroup(const posix_spawnattr_t* restrict attr,
                              pid_t* restrict pgroup) {
    if (attr == NULL || pgroup == NULL)
        return EINVAL;

    *pgroup = attr->pgroup;

    return 0;
}

int posix_spawnattr_setpgroup(posix_spawnattr_t* attr, pid_t pgroup) {
    if (attr == NULL)
        return EINVAL;

    attr->pgroup = pgroup;

    return 0;
}

int posix_spawnattr_getsigmask(const posix_spawnattr_t* restrict attr,
                               sigset_t* restrict sigmask) {
    if (attr == NULL || sigmask == NULL)
        return EINVAL;

    *sigmask = attr->sigmask;

    return 0;
}

int posix_spawnattr_setsigmask(posix_spawnattr_t* attr,
                               const sigset_t* restrict sigmask) {
    if (attr == NULL || sigmask == NULL)
        return EINVAL;

    attr->sigmask = *sigmask;

    return 0;
}

int posix_spawnattr_getsigdefault(const posix_spawnattr_t* restrict attr,
                                  sigset_t* restrict sigdefault) {
    if (attr == NULL || sigdefault == NULL)
        return EINVAL;

    *sigdefault = attr->sigdefault;

    return 0;
}

int posix_spawnattr_setsigdefault(posix_spawnattr_t* attr,
                                  const sigset_t* restrict sigdefault) {
    if (attr == NULL || sigdefault == NULL)
        return EINVAL;

    attr->sigdefault = *sigdefault;

    return 0;
}
