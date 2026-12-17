#pragma once

#include <stddef.h>

/*
 * astia libc — <stdlib.h>
 *
 * Program control, conversions, searching/sorting, pseudo-random numbers.
 *
 * Environment storage is kept in the process image (the CRT supplies the
 * initial environ vector); the mutators copy that vector when it first needs
 * to grow.  This is enough for shell exports without a kernel environment
 * syscall.
 * Floating parsing (atof/strtod) waits for the float formatting layer.
 */

#include <stddef.h>

#ifndef ASTIA_NORETURN
#if defined(__cplusplus)
#define ASTIA_NORETURN [[noreturn]]
#else
#define ASTIA_NORETURN _Noreturn
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

char*       getenv(const char* name);
int         setenv(const char* name, const char* value, int overwrite);
int         unsetenv(const char* name);
const char* getprogname(void);
int         putenv(char* string);

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767

/* memory */
void* malloc(size_t size);
void  free(void* ptr);
void* calloc(size_t nmemb, size_t size);
void* realloc(void* ptr, size_t size);
int   posix_memalign(void** memptr, size_t alignment, size_t size);
void* aligned_alloc(size_t alignment, size_t size);

char* mkdtemp(char* template_name);
int   system(const char* command);

/* filesystem */
char* realpath(const char* path, char* resolved_path);

/* program */
ASTIA_NORETURN void abort(void);
int                 atexit(void (*function)(void));
ASTIA_NORETURN void exit(int status);
ASTIA_NORETURN void _Exit(int status);

/* string conversions */
int                atoi(const char* nptr);
long               atol(const char* nptr);
long long          atoll(const char* nptr);
long               strtol(const char* nptr, char** endptr, int base);
unsigned long      strtoul(const char* nptr, char** endptr, int base);
long long          strtoll(const char* nptr, char** endptr, int base);
unsigned long long strtoull(const char* nptr, char** endptr, int base);
double             strtod(const char* nptr, char** endptr);
float              strtof(const char* nptr, char** endptr);
long double        strtold(const char* nptr, char** endptr);
double             atof(const char* nptr);

typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    long quot;
    long rem;
} ldiv_t;

typedef struct {
    long long quot;
    long long rem;
} lldiv_t;

div_t   div(int numerator, int denominator);
ldiv_t  ldiv(long numerator, long denominator);
lldiv_t lldiv(long long numerator, long long denominator);

/* C also puts the multibyte conversions in <stdlib.h>; the implementations
 * live in wchar.c and wchar.h declares the same prototypes. */
int    mblen(const char* src, size_t n);
int    mbtowc(wchar_t* dst, const char* src, size_t n);
int    wctomb(char* dst, wchar_t wc);
size_t mbstowcs(wchar_t* dst, const char* src, size_t n);
size_t wcstombs(char* dst, const wchar_t* src, size_t n);

/* math (the half that cannot silently overflow) */
int       abs(int j);
long      labs(long j);
long long llabs(long long j);

/* searching and sorting */
void  qsort(void* base, size_t nmemb, size_t size,
            int (*compar)(const void*, const void*));
void* bsearch(const void* key, const void* base, size_t nmemb, size_t size,
              int (*compar)(const void*, const void*));

/* pseudo-random numbers (implementation-defined sequence, per the standard) */
int  rand(void);
void srand(unsigned seed);

/* BSD pseudo-random numbers (rand()'s wider cousin) */
long random(void);
void srandom(unsigned int seed);

/* cryptographic random bytes from the kernel CSPRNG */
__UINT32_TYPE__ arc4random(void);
void            arc4random_buf(void* buffer, size_t length);
__UINT32_TYPE__ arc4random_uniform(__UINT32_TYPE__ upper_bound);

#define MB_CUR_MAX 4
#ifdef __cplusplus
} /* extern "C" */
#endif
