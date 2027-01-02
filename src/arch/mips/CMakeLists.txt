set(ASTIA_LIBC_ARCH_SOURCES
    # The double-precision set is shared; only the fused multiply-add stays
    # arch-specific.
    ${PROJECT_SOURCE_DIR}/src/math/portable/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fma.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    ${CMAKE_CURRENT_SOURCE_DIR}/raw_syscall.S)

# The PSP has no thread pointer register: its toolchain file compiles with
# -femulated-tls and libc supplies the runtime hook.  It also has no libgcc,
# so the 8-byte atomics that pthread_once needs come from the O32 runtime
# sources.
if (CMAKE_SYSTEM_PROCESSOR STREQUAL "mipsel")
    list(APPEND ASTIA_LIBC_ARCH_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/process/emutls.c
        ${PROJECT_SOURCE_DIR}/tools/mips32-runtime/atomic.c)
endif ()
set(ASTIA_LIBC_ARCH_SOURCES ${ASTIA_LIBC_ARCH_SOURCES} PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/mips PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# MIPS DSO links need the target triple and lld.
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target ${CMAKE_C_COMPILER_TARGET} -fuse-ld=lld -no-pie
    PARENT_SCOPE)

# These translation units are the math library itself: calls like sqrt() must
# stay calls, not become builtins that expand back into the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${PROJECT_SOURCE_DIR}/src/math/portable/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fma.c
    PARENT_SCOPE)
