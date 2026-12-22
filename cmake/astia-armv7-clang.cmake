# Clang cross toolchain for Astia userspace on ARMv7-A (32-bit).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  The driver target is armv7-linux-gnueabihf so
# clang invokes ld.lld directly with the ARM emulation; the code is ARM-mode
# software-float.  ARM uses TLS variant I with the thread pointer in
# TPIDRURO (read with "mrc p15, 0, rX, c13, c0, 3"), which the kernel loader
# mirrors.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR armv7)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET armv7-linux-gnueabihf)
set(CMAKE_CXX_COMPILER_TARGET armv7-linux-gnueabihf)
set(CMAKE_ASM_COMPILER_TARGET armv7-linux-gnueabihf)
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
        -target armv7-linux-gnueabihf
        -march=armv7-a
        -marm
        -mfloat-abi=soft
        -ffreestanding
        -fno-builtin
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_CXX_FLAGS_INIT "${_astia_user_flags_string} -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT "-target armv7-linux-gnueabihf -march=armv7-a -marm -mfloat-abi=soft")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-target armv7-linux-gnueabihf -fuse-ld=lld -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-target armv7-linux-gnueabihf -fuse-ld=lld -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
