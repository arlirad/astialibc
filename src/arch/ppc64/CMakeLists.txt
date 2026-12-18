set(ASTIA_LIBC_ARCH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/clzti2.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/divti3.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixtfdi.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixtfti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixunstfdi.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixunstfti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatditf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floattidf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floattitf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatunditf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatuntidf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qadd.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qdiv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qmul.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qsub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/math.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/udivmodti4.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/udivti3.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/ppc64 PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# ppc64 DSO links need the target triple and lld.
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target ${CMAKE_C_COMPILER_TARGET} -fuse-ld=lld -no-pie
    PARENT_SCOPE)

# Static images address TLS through the ABI's fixed TP bias (r13), so
# local-exec avoids a __tls_get_addr call into a loader that does not exist.
# libc.so keeps its own model.
set(ASTIA_LIBC_ARCH_STATIC_TLS_MODEL -ftls-model=local-exec PARENT_SCOPE)

# These translation units ARE the soft-float / double-double runtime: calls
# like __gcc_qadd must stay calls, not become builtins that expand back into
# the same function.
set(ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/math/clzti2.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/divti3.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixtfdi.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixtfti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixunstfdi.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/fixunstfti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatditf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floattidf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floattitf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatunditf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/floatuntidf.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qadd.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qdiv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qmul.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/gcc_qsub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/udivmodti4.c
    ${CMAKE_CURRENT_SOURCE_DIR}/math/udivti3.c
    PARENT_SCOPE)
