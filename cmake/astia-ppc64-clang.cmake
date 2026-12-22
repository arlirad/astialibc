# Clang cross toolchain for Astia userspace on ppc64 (PowerPC64 ELFv2, big endian).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  ELFv2 keeps function symbols direct (no ELFv1
# .opd descriptors) and reserves r2 (TOC) and r13 (thread pointer).

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ppc64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET powerpc64-unknown-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET powerpc64-unknown-linux-gnu)
set(CMAKE_ASM_COMPILER_TARGET powerpc64-unknown-linux-gnu)
set(CMAKE_AR llvm-ar CACHE FILEPATH "LLVM archiver")
set(CMAKE_RANLIB llvm-ranlib CACHE FILEPATH "LLVM ranlib")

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
        -target powerpc64-unknown-linux-gnu
        -mcpu=power8
        -mabi=elfv2
        -mbig-endian
        -ffreestanding
        -fno-builtin
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -ffunction-sections
        -fdata-sections
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_CXX_FLAGS_INIT "${_astia_user_flags_string} -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT
        "-target powerpc64-unknown-linux-gnu -mcpu=power8 -mabi=elfv2 -mbig-endian")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-target powerpc64-unknown-linux-gnu -fuse-ld=lld -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT
        "-target powerpc64-unknown-linux-gnu -fuse-ld=lld -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
