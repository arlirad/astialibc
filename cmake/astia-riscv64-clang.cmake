# Clang cross toolchain for Astia userspace on RISC-V 64.
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional bare-metal ELF triple.  RISC-V uses TLS variant I: tp (x4)
# points at the TCB and the static TLS image follows it (the kernel hands the
# userspace thread pointer over with a 16-byte lead, like AArch64/MIPS/SPARC).
#
# -march/-mabi match the kernel's U-mode baseline (rv64gc, lp64d).  QEMU's
# riscv64 port keeps U-mode floating point disabled until FP ownership lands,
# so boot-critical code must avoid FP instructions, but the ABI and the ISA
# stay compatible with the kernel and the existing fixtures.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET riscv64-unknown-elf)
set(CMAKE_CXX_COMPILER_TARGET riscv64-unknown-elf)
set(CMAKE_ASM_COMPILER_TARGET riscv64-unknown-elf)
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
        -target riscv64-unknown-elf
        -march=rv64gc_zicsr_zifencei_zicntr
        -mabi=lp64d
        -mcmodel=medany
        -msmall-data-limit=0
        -ffreestanding
        -fno-builtin
        -fno-pic
        -fno-pie
        -fno-stack-protector
        -fno-asynchronous-unwind-tables
        -nostdinc
        -isystem ${_astia_clang_resource_dir}/include
)

string(JOIN " " _astia_user_flags_string ${_astia_user_flags})
set(CMAKE_C_FLAGS_INIT "${_astia_user_flags_string}")
set(CMAKE_CXX_FLAGS_INIT "${_astia_user_flags_string} -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT
        "-target riscv64-unknown-elf -march=rv64imac_zicsr_zifencei_zicntr -mabi=lp64 -mcmodel=medany -fno-pic -fno-pie")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-target riscv64-unknown-elf -fuse-ld=lld -nostdlib -nostartfiles -nodefaultlibs -static -Wl,-no-pie"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-target riscv64-unknown-elf -fuse-ld=lld")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
