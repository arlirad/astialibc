#pragma once

/*
 * astia libc — <stdio_ext.h>
 *
 * The GNU stdio extensions: the ones this library can actually observe
 * (buffer state, error flag) are real functions; programs that probe for
 * them get the fast paths instead of copying through the buffer.
 */

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

size_t      __fpending(FILE* stream);
size_t      __freadahead(FILE* stream);
const char* __freadptr(FILE* stream, size_t* sizep);
void        __freadptrinc(FILE* stream, size_t size);
void        __fseterr(FILE* stream);
int         __fpurge(FILE* stream);

#ifdef __cplusplus
}
#endif
