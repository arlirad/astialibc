#pragma once

#include <sys/types.h>

#define major(dev) ((unsigned) (((dev) >> 8) & 0xfff))
#define minor(dev) ((unsigned) (((dev) & 0xff) | (((dev) >> 12) & 0xfff00)))
#define makedev(ma, mi) \
    ((dev_t) ((((ma) & 0xfff) << 8) | ((mi) & 0xff) | (((mi) & 0xfff00) << 12)))
