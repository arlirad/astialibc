set(ASTIA_LIBC_ARCH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/x86_64 PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# The x86_64 bare-metal driver already selects ld.
set(ASTIA_LIBC_ARCH_LINK_TARGET PARENT_SCOPE)

# This translation unit is the math library itself: calls like sqrt() must
# stay calls, not become builtins that expand back into the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    PARENT_SCOPE)
