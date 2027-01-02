# Target architecture selection.
#
# The top-level build includes this directory to collect the architecture's
# translation units.  Each subdirectory appends to ASTIA_LIBC_ARCH_SOURCES and
# publishes its startup object and DSO link arguments, which this file forwards
# to the top-level scope.  That is the same split astiakrn uses under
# src/arch/.

if (CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    add_subdirectory(aarch64)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "mips" OR
        CMAKE_SYSTEM_PROCESSOR STREQUAL "mipsel")
    add_subdirectory(mips)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "sparc")
    add_subdirectory(sparc)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "mips64")
    add_subdirectory(mips64)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "armv7")
    add_subdirectory(armv7)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "i686")
    add_subdirectory(i686)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc32")
    add_subdirectory(ppc32)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc64")
    add_subdirectory(ppc64)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "riscv64")
    add_subdirectory(riscv64)
else ()
    add_subdirectory(x86_64)
endif ()

foreach(_astia_arch_variable
        ASTIA_LIBC_ARCH_SOURCES
        ASTIA_LIBC_ARCH_INCLUDE_DIR
        ASTIA_LIBC_ARCH_CRT0
        ASTIA_LIBC_ARCH_LINK_TARGET
        ASTIA_LIBC_ARCH_STATIC_TLS_MODEL
        ASTIA_LIBC_ARCH_NO_BUILTIN_SOURCES)
    set(${_astia_arch_variable} "${${_astia_arch_variable}}" PARENT_SCOPE)
endforeach ()
