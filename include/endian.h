#pragma once

#include <stdint.h>

/* Both supported targets are little-endian; keep the byte-order names the
 * math library's shared headers expect. */
#define __LITTLE_ENDIAN 1234
#define __BIG_ENDIAN 4321
#define __PDP_ENDIAN 3412
#define __BYTE_ORDER __LITTLE_ENDIAN

#define BIG_ENDIAN __BIG_ENDIAN
#define LITTLE_ENDIAN __LITTLE_ENDIAN
#define PDP_ENDIAN __PDP_ENDIAN
#define BYTE_ORDER __BYTE_ORDER

static inline uint16_t __bswap16(uint16_t value) {
    return (uint16_t) (value << 8 | value >> 8);
}

static inline uint32_t __bswap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xff00u) | (value << 8 & 0xff0000u) |
           value << 24;
}

static inline uint64_t __bswap64(uint64_t value) {
    return (uint64_t) __bswap32((uint32_t) value) << 32 |
           __bswap32((uint32_t) (value >> 32));
}

#define htobe16(value) __bswap16(value)
#define be16toh(value) __bswap16(value)
#define htobe32(value) __bswap32(value)
#define be32toh(value) __bswap32(value)
#define htobe64(value) __bswap64(value)
#define be64toh(value) __bswap64(value)
#define htole16(value) ((uint16_t) (value))
#define le16toh(value) ((uint16_t) (value))
#define htole32(value) ((uint32_t) (value))
#define le32toh(value) ((uint32_t) (value))
#define htole64(value) ((uint64_t) (value))
#define le64toh(value) ((uint64_t) (value))
