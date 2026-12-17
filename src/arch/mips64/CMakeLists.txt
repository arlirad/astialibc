set(ASTIA_LIBC_ARCH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fma.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/mips64 PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# MIPS DSO links need the target triple and lld.
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target ${CMAKE_C_COMPILER_TARGET} -fuse-ld=lld -no-pie
    PARENT_SCOPE)

# These translation units are the math library itself: calls like sqrt() must
# stay calls, not become builtins that expand back into the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    PARENT_SCOPE)

# These translation units are the math library itself: calls like sqrt() must
# stay calls, not become builtins that expand back into the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    PARENT_SCOPE)

# Variant-I TLS is addressed from TP+16 (%tprel), so a static image can use
# local-exec and avoid a __tls_get_addr call into a loader that does not
# exist.  libc.so keeps its own initial-exec.  TP+0/TP+8 stay uncommitted:
# the 16-byte TCB prologue is reserved and pthreads will standardize it.
set(ASTIA_LIBC_ARCH_STATIC_TLS_MODEL -ftls-model=local-exec PARENT_SCOPE)
