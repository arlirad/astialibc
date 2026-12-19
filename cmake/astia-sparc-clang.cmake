# Clang cross toolchain for Astia userspace on SPARC V8 (32-bit).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  The driver target is sparc-linux-gnu so clang
# invokes ld.lld directly with the SPARC emulation.  SPARC uses TLS variant I
# with the thread pointer in %g7, which the kernel loader mirrors.
#
# clang keeps 128-bit long double on SPARC while the sparc-elf libgcc has no
# soft-quad helpers (its long double is 64-bit).  The V8 FPU has no quad
# unit, so the build stays on clang's soft-quad lowering, whose _Q_* libcalls
# are provided by the archive built with tools/sparc-softfp-quad.sh.
# -mcpu=v8 is required: the generic SPARC default enables V9-only encodings
# (movcc, %icc branches) that a V8 CPU rejects.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR sparc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET sparc-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET sparc-linux-gnu)
set(CMAKE_ASM_COMPILER_TARGET sparc-linux-gnu)
set(CMAKE_AR llvm-ar CACHE FILEPATH "LLVM archiver")
set(CMAKE_RANLIB llvm-ranlib CACHE FILEPATH "LLVM ranlib")

# lld has no SPARC backend, so the links go through the GNU bfd linker from
# the sparc-elf toolchain.  ASTIA_SPARC_LD overrides the PATH lookup.
find_program(ASTIA_SPARC_LD_EXECUTABLE NAMES sparc-elf-ld sparc64-elf-ld)
if (DEFINED ENV{ASTIA_SPARC_LD})
    set(ASTIA_SPARC_LD_EXECUTABLE "$ENV{ASTIA_SPARC_LD}")
endif ()
if (NOT ASTIA_SPARC_LD_EXECUTABLE)
    message(FATAL_ERROR "SPARC bfd linker not found; install sparc-elf binutils or set ASTIA_SPARC_LD")
endif ()
set(_astia_sparc_ld -fuse-ld=${ASTIA_SPARC_LD_EXECUTABLE})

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
        -target sparc-linux-gnu
        -ffreestanding
        -fno-builtin
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -mcpu=v8
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_CXX_FLAGS_INIT "${_astia_user_flags_string} -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT "-target sparc-linux-gnu -mcpu=v8")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "${_astia_sparc_ld} -target sparc-linux-gnu -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_astia_sparc_ld} -target sparc-linux-gnu -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
