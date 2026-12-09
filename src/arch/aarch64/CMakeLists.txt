set(ASTIA_LIBC_ARCH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fma.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# AArch64 DSO links need the target triple and lld.
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target ${CMAKE_C_COMPILER_TARGET} -fuse-ld=lld
    PARENT_SCOPE)

# These translation units are the math library itself: calls like sqrt() must
# stay calls, not become builtins that expand back into the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fma.c
    PARENT_SCOPE)
