#include <glob.h>
#include <fnmatch.h>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    char** entries;
    size_t count;
    size_t capacity;
    int    flags;
    int    fnflags;
    int (*errfunc)(const char*, int);
    int status;
} glob_state;

static int state_add(glob_state* state, const char* path, int slash) {
    size_t length = strlen(path);
    char*  copy   = malloc(length + (slash ? 2 : 1));

    if (copy == NULL)
        return -1;

    memcpy(copy, path, length);

    if (slash)
        copy[length++] = '/';

    copy[length] = '\0';

    if (state->count == state->capacity) {
        size_t capacity = state->capacity ? state->capacity * 2 : 16;
        char** grown    = realloc(state->entries, capacity * sizeof(char*));

        if (grown == NULL) {
            free(copy);

            return -1;
        }

        state->entries  = grown;
        state->capacity = capacity;
    }

    state->entries[state->count++] = copy;

    return 0;
}

static void state_free(glob_state* state) {
    size_t index;

    for (index = 0; index < state->count; ++index) {
        free(state->entries[index]);
    }

    free(state->entries);

    state->entries  = NULL;
    state->count    = 0;
    state->capacity = 0;
}

static void report_error(glob_state* state, const char* path, int error) {
    if (!(state->flags & GLOB_ERR))
        return;

    if (state->errfunc != NULL)
        state->errfunc(path, error);

    state->status = GLOB_ABORTED;
}

static char* path_join(const char* directory, const char* name) {
    size_t directory_length = strlen(directory);
    size_t name_length      = strlen(name);
    size_t size             = directory_length + name_length + 2;
    char*  path             = malloc(size);

    if (path == NULL)
        return NULL;

    if (directory_length == 0)
        snprintf(path, size, "%s", name);
    else if (directory_length == 1 && directory[0] == '/')
        snprintf(path, size, "/%s", name);
    else
        snprintf(path, size, "%s/%s", directory, name);

    return path;
}

static void add_terminal(glob_state* state, const char* path, int trailing) {
    struct stat info;
    int         have = stat(path, &info) == 0;

    if (!have) {
        if (errno != ENOENT && errno != ENOTDIR)
            report_error(state, path, errno);

        if (trailing)
            return;
    }

    if (trailing && (!have || !S_ISDIR(info.st_mode)))
        return;

    {
        size_t length = strlen(path);
        int    slash  = 0;

        if (have && S_ISDIR(info.st_mode) && (trailing || (state->flags & GLOB_MARK)))
            slash = length == 0 || path[length - 1] != '/';

        if (state_add(state, path, slash) != 0)
            state->status = GLOB_NOSPACE;
    }
}

static int has_magic(const char* pattern, int noescape) {
    while (*pattern) {
        if (*pattern == '*' || *pattern == '?' || *pattern == '[')
            return 1;

        if (*pattern == '\\' && !noescape && pattern[1] != '\0') {
            pattern += 2;

            continue;
        }

        ++pattern;
    }

    return 0;
}

static int component_literal(const char* component, int noescape, char* out) {
    size_t index = 0;

    while (*component) {
        if (*component == '*' || *component == '?' || *component == '[')
            return 0;

        if (*component == '\\' && !noescape) {
            ++component;

            if (*component == '\0') {
                out[index++] = '\\';
                break;
            }
        }

        out[index++] = *component++;
    }

    out[index] = '\0';

    return 1;
}

static int is_dot_entry(const char* name) {
    if (name[0] != '.')
        return 0;

    if (name[1] == '\0')
        return 1;

    return name[1] == '.' && name[2] == '\0';
}

static void glob_walk(glob_state* state, const char* directory, char** components,
                      size_t index, size_t count, int trailing) {
    char* literal;
    size_t literal_size;

    if (state->status != 0)
        return;

    if (index == count) {
        add_terminal(state, directory, trailing);

        return;
    }

    literal_size = strlen(components[index]) + 1;
    literal      = malloc(literal_size);

    if (literal == NULL) {
        state->status = GLOB_NOSPACE;

        return;
    }

    if (component_literal(components[index], state->flags & GLOB_NOESCAPE, literal)) {
        char* path = path_join(directory, literal);

        free(literal);

        if (path == NULL) {
            state->status = GLOB_NOSPACE;

            return;
        }

        if (index + 1 == count) {
            add_terminal(state, path, trailing);
        }
        else {
            struct stat info;

            if (stat(path, &info) == 0) {
                if (S_ISDIR(info.st_mode))
                    glob_walk(state, path, components, index + 1, count, trailing);
            }
            else if (errno != ENOENT && errno != ENOTDIR) {
                report_error(state, path, errno);
            }
        }

        free(path);

        return;
    }

    free(literal);

    {
        const char* scan  = directory[0] != '\0' ? directory : ".";
        DIR*        stream = opendir(scan);

        if (stream == NULL) {
            report_error(state, scan, errno);

            return;
        }

        {
            struct dirent* entry;

            errno = 0;

            while ((entry = readdir(stream)) != NULL) {
                char* path;

                if (is_dot_entry(entry->d_name) &&
                    !(components[index][0] == '.' || (state->flags & GLOB_PERIOD))) {
                    errno = 0;

                    continue;
                }

                if (fnmatch(components[index], entry->d_name, state->fnflags) != 0) {
                    errno = 0;

                    continue;
                }

                path = path_join(directory, entry->d_name);

                if (path == NULL) {
                    state->status = GLOB_NOSPACE;

                    break;
                }

                if (index + 1 == count) {
                    add_terminal(state, path, trailing);
                }
                else {
                    struct stat info;

                    if (stat(path, &info) == 0) {
                        if (S_ISDIR(info.st_mode))
                            glob_walk(state, path, components, index + 1, count, trailing);
                    }
                    else if (errno != ENOENT && errno != ENOTDIR) {
                        report_error(state, path, errno);
                    }
                }

                free(path);

                errno = 0;

                if (state->status != 0)
                    break;
            }

            if (state->status == 0 && errno != 0)
                report_error(state, scan, errno);
        }

        closedir(stream);
    }
}

static int compare_entries(const void* left, const void* right) {
    return strcmp(*(char* const*) left, *(char* const*) right);
}

int glob(const char* pattern, int flags, int (*errfunc)(const char* epath, int eerrno),
         glob_t* pglob) {
    glob_state state;
    char*      storage;
    char**     components;
    size_t     component_count = 0;
    size_t     slots;
    size_t     offset;
    size_t     old_count  = 0;
    char**     old_pathv  = NULL;
    char**     pathv;
    const char* scan;
    int        absolute;
    int        trailing;
    size_t     length;
    int        magic;
    size_t     index;

    if (pattern == NULL || pglob == NULL)
        return GLOB_NOMATCH;

    length   = strlen(pattern);
    absolute = pattern[0] == '/';
    trailing = length > 0 && pattern[length - 1] == '/' && !(absolute && length == 1);

    magic    = has_magic(pattern, flags & GLOB_NOESCAPE);

    storage = malloc(length + 1);

    if (storage == NULL)
        return GLOB_NOSPACE;

    memcpy(storage, pattern, length + 1);

    components = malloc((length + 1) * sizeof(char*));

    if (components == NULL) {
        free(storage);

        return GLOB_NOSPACE;
    }

    scan = pattern;

    while (*scan) {
        const char* start;
        size_t      offset_in_pattern;

        while (*scan == '/') {
            ++scan;
        }

        if (*scan == '\0')
            break;

        start             = scan;
        offset_in_pattern = (size_t) (start - pattern);

        while (*scan != '\0' && *scan != '/') {
            ++scan;
        }

        components[component_count++] = storage + offset_in_pattern;
        storage[offset_in_pattern + (size_t) (scan - start)] = '\0';
    }

    state.entries  = NULL;
    state.count    = 0;
    state.capacity = 0;
    state.flags    = flags;
    state.fnflags  = FNM_PATHNAME | (flags & GLOB_PERIOD ? 0 : FNM_PERIOD) |
                    (flags & GLOB_NOESCAPE ? FNM_NOESCAPE : 0);
    state.errfunc = errfunc;
    state.status  = 0;

    glob_walk(&state, absolute ? "/" : "", components, 0, component_count, trailing);

    if (state.status == 0 && state.count == 0 &&
        ((flags & GLOB_NOCHECK) || ((flags & GLOB_NOMAGIC) && !magic))) {
        if (state_add(&state, pattern, 0) != 0)
            state.status = GLOB_NOSPACE;
    }

    free(components);
    free(storage);

    if (state.status == GLOB_NOSPACE) {
        state_free(&state);

        return GLOB_NOSPACE;
    }

    if (state.status == GLOB_ABORTED) {
        state_free(&state);

        return GLOB_ABORTED;
    }

    if (state.count == 0) {
        state_free(&state);

        return GLOB_NOMATCH;
    }

    if (!(flags & GLOB_NOSORT) && state.count > 1)
        qsort(state.entries, state.count, sizeof(char*), compare_entries);

    offset = (flags & GLOB_DOOFFS) ? pglob->gl_offs : 0;

    if (flags & GLOB_APPEND) {
        old_count = pglob->gl_pathc;
        old_pathv = pglob->gl_pathv;

        if (old_count > 0 && old_pathv == NULL)
            old_count = 0;
    }

    slots = offset + old_count + state.count + 1;
    pathv = malloc(slots * sizeof(char*));

    if (pathv == NULL) {
        state_free(&state);

        return GLOB_NOSPACE;
    }

    for (index = 0; index < offset; ++index) {
        pathv[index] = NULL;
    }

    if (old_count > 0)
        memcpy(pathv + offset, old_pathv + offset, old_count * sizeof(char*));

    for (index = 0; index < state.count; ++index) {
        pathv[offset + old_count + index] = state.entries[index];
    }

    pathv[offset + old_count + state.count] = NULL;

    if (old_count > 0)
        free(old_pathv);

    free(state.entries);

    pglob->gl_pathc = old_count + state.count;
    pglob->gl_pathv = pathv;
    pglob->gl_offs  = offset;

    return 0;
}

void globfree(glob_t* pglob) {
    size_t index;

    if (pglob == NULL)
        return;

    if (pglob->gl_pathv != NULL) {
        for (index = 0; index < pglob->gl_pathc; ++index) {
            free(pglob->gl_pathv[pglob->gl_offs + index]);
        }

        free(pglob->gl_pathv);
    }

    pglob->gl_pathc = 0;
    pglob->gl_pathv = NULL;
    pglob->gl_offs  = 0;
}
