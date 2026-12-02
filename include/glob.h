#pragma once

/*
 * astia libc — <glob.h>
 *
 * POSIX pathname generation.  Patterns are expanded component by component
 * with fnmatch(); results are heap-allocated and released by globfree().
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    size_t gl_pathc;
    char** gl_pathv;
    size_t gl_offs;
} glob_t;

#define GLOB_ERR      0x01
#define GLOB_MARK     0x02
#define GLOB_NOSORT   0x04
#define GLOB_DOOFFS   0x08
#define GLOB_NOCHECK  0x10
#define GLOB_NOESCAPE 0x20
#define GLOB_PERIOD   0x40
#define GLOB_NOMAGIC  0x200
#define GLOB_APPEND   0x1000

#define GLOB_NOSPACE 1
#define GLOB_ABORTED 2
#define GLOB_NOMATCH 3

void globfree(glob_t* pglob);
int  glob(const char* pattern, int flags, int (*errfunc)(const char* epath, int eerrno),
          glob_t* pglob);

#ifdef __cplusplus
}
#endif
