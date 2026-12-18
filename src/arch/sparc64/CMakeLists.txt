set(ASTIA_LIBC_ARCH_SOURCES
    # SPARC V9 has no arch-specialised math implementation: it uses the
    # shared portable C set.
    ${PROJECT_SOURCE_DIR}/src/math/portable/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    PARENT_SCOPE)

# SPARC V9 has native 64-bit atomics and hardware quad-precision, so the V8
# support files (atomic.c, math/quad_stubs.c) are not needed here.

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/sparc64 PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# SPARC64 DSO links need the target triple and the bfd linker (lld has no
# SPARC backend).
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target ${CMAKE_C_COMPILER_TARGET} ${_astia_sparc64_ld} -no-pie
    PARENT_SCOPE)
