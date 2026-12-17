# Clang cross toolchain for Astia userspace on SPARC V9 (64-bit, big endian).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  SPARC V9 uses TLS variant I with the thread
# pointer in %g7, which the kernel loader mirrors.
#
# lld has no SPARC backend, so the links go through GNU bfd ld from a
# sparc64 toolchain.  ASTIA_SPARC64_GCC overrides the cross-gcc lookup.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR sparc64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET sparc64-unknown-elf)
set(CMAKE_ASM_COMPILER_TARGET sparc64-unknown-elf)
set(CMAKE_AR llvm-ar CACHE FILEPATH "LLVM archiver")
set(CMAKE_RANLIB llvm-ranlib CACHE FILEPATH "LLVM ranlib")

# clang's *-elf driver hands the link to a program literally named "gcc"
# from PATH (the host gcc by default, which cannot link SPARC objects).
# Point -B at a directory whose gcc is the sparc64 cross gcc: the link then
# runs through sparc64-elf-ld with the right emulation.
find_program(ASTIA_SPARC64_GCC_EXECUTABLE NAMES sparc64-elf-gcc sparc64-linux-gnu-gcc)
if (DEFINED ENV{ASTIA_SPARC64_GCC})
    set(ASTIA_SPARC64_GCC_EXECUTABLE "$ENV{ASTIA_SPARC64_GCC}")
endif ()
if (NOT ASTIA_SPARC64_GCC_EXECUTABLE)
    message(FATAL_ERROR "sparc64 cross gcc not found; install sparc64 gcc/binutils or set ASTIA_SPARC64_GCC")
endif ()
set(_astia_sparc64_driver_dir ${CMAKE_BINARY_DIR}/sparc64-link-driver)
file(MAKE_DIRECTORY ${_astia_sparc64_driver_dir})
file(CREATE_LINK ${ASTIA_SPARC64_GCC_EXECUTABLE} ${_astia_sparc64_driver_dir}/gcc SYMBOLIC)
set(_astia_sparc64_ld -B${_astia_sparc64_driver_dir})

execute_process(
        COMMAND ${CMAKE_C_COMPILER} -print-resource-dir
        OUTPUT_VARIABLE _astia_clang_resource_dir
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _astia_clang_resource_status
)
if (_astia_clang_resource_status)
    message(FATAL_ERROR "Unable to locate Clang resource headers")
endif ()

set(_astia_user_flags
        -target sparc64-unknown-elf
        -m64
        -mcpu=v9
        -ffreestanding
        -fno-builtin
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -mhard-quad-float
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_ASM_FLAGS_INIT "-target sparc64-unknown-elf -m64 -mcpu=v9")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "${_astia_sparc64_ld} -target sparc64-unknown-elf -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT
        "${_astia_sparc64_ld} -target sparc64-unknown-elf -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
