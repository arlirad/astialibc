#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>

struct utimbuf {
    time_t actime;
    time_t modtime;
};

int utime(const char* path, const struct utimbuf* value);

#ifdef __cplusplus
}
#endif
