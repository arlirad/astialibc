# Clang cross toolchain for Astia userspace on the Sony PSP (Allegrex).
#
# Allegrex is a little-endian MIPS II core with some MIPS32 additions; several
# MIPS32 encodings (SPECIAL2 mul/madd/clz, ldc1/sdc1, traps, rdhwr) decode as
# something else there, so code is generated for plain MIPS II.  The syscall
# ABI and startup frame are the O32 ones of the mips port, little endian.
#
# The kernel does not save FP state on this port, hence soft float.  There is
# no UserLocal/rdhwr thread pointer either: TLS goes through
# __emutls_get_address (src/arch/mips/process/emutls.c).
# -mno-check-zero-division keeps teq out of divisions.  -mno-gpopt: lld puts
# .sdata/.sbss out of GPREL16 range of _gp in these images.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR mipsel)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET mipsel-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET mipsel-linux-gnu)
set(CMAKE_ASM_COMPILER_TARGET mipsel-linux-gnu)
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

set(_astia_psp_arch_flags
        -target mipsel-linux-gnu
        -march=mips2
        -mabi=32
        -EL
        -msoft-float
        -mno-check-zero-division
        -mno-abicalls
        -mno-gpopt
        -fno-pic
        -femulated-tls
)

set(_astia_user_flags
        ${_astia_psp_arch_flags}
        -ffreestanding
        -fno-builtin
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
string(JOIN " " _astia_psp_arch_flags_string ${_astia_psp_arch_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_CXX_FLAGS_INIT "${_astia_user_flags_string} -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT "${_astia_psp_arch_flags_string}")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-target mipsel-linux-gnu -fuse-ld=lld -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)

# Static executables only: there is no dynamic loader on this port.
set(ASTIA_LIBC_BUILD_SHARED OFF)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
