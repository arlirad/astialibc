# Clang cross toolchain for Astia userspace on SPARC V9 (64-bit, big endian).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  SPARC V9 uses TLS variant I with the thread
# pointer in %g7, which the kernel loader mirrors.
#
# lld has no SPARC backend, so the links go through GNU bfd ld from a
# sparc64 toolchain.  ASTIA_SPARC64_LD overrides the PATH lookup.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR sparc64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET sparcv9-linux-gnu)
set(CMAKE_ASM_COMPILER_TARGET sparcv9-linux-gnu)
set(CMAKE_AR llvm-ar CACHE FILEPATH "LLVM archiver")
set(CMAKE_RANLIB llvm-ranlib CACHE FILEPATH "LLVM ranlib")

find_program(ASTIA_SPARC64_LD_EXECUTABLE NAMES sparc64-elf-ld sparc64-linux-gnu-ld)
if (DEFINED ENV{ASTIA_SPARC64_LD})
    set(ASTIA_SPARC64_LD_EXECUTABLE "$ENV{ASTIA_SPARC64_LD}")
endif ()
if (NOT ASTIA_SPARC64_LD_EXECUTABLE)
    message(FATAL_ERROR "SPARC64 bfd linker not found; install sparc64 binutils or set ASTIA_SPARC64_LD")
endif ()
set(_astia_sparc64_ld -fuse-ld=${ASTIA_SPARC64_LD_EXECUTABLE})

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
        -target sparcv9-linux-gnu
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
set(CMAKE_ASM_FLAGS_INIT "-target sparcv9-linux-gnu -m64 -mcpu=v9")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "${_astia_sparc64_ld} -target sparcv9-linux-gnu -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT
        "${_astia_sparc64_ld} -target sparcv9-linux-gnu -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
