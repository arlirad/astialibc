# Clang cross toolchain for Astia userspace on ppc32 (PowerPC, 32-bit, big endian).
#
# Same boundary as the other arch files: userspace sees only Astia's headers
# and libc, the compiler contributes language builtins, and the target is a
# conventional ELF triple.  ppc32 uses the SysV ABI (no ELFv1 .opd function
# descriptors, e_flags 0) and is big-endian by default; -mbig-endian is kept
# explicit.  The kernel thread pointer is r13 (TCB base, TLS image at r13+16),
# and r2 is the compiler TLS base the kernel derives from it
# (r13 + 0x7010 = TLS image start + PowerPC TLS_TP_OFFSET 0x7000).  r2 is not
# used as a TOC pointer: non-PIC code does not touch it and clang's ppc32 PIC
# code uses r30 as its GOT base.
#
# Compilation targets powerpc-unknown-elf.  Linking with that triple would
# make clang delegate to the host GCC, so the link flags in
# src/arch/ppc32/CMakeLists.txt select powerpc-linux-gnu, where clang invokes
# ld.lld directly (lld has a PPC32 backend).

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ppc32)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler")
set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler")
set(CMAKE_ASM_COMPILER clang CACHE FILEPATH "Clang assembler driver")
set(CMAKE_C_COMPILER_TARGET powerpc-unknown-elf)
set(CMAKE_CXX_COMPILER_TARGET powerpc-unknown-elf)
set(CMAKE_ASM_COMPILER_TARGET powerpc-unknown-elf)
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
        -target powerpc-unknown-elf
        -m32
        -mbig-endian
        -mno-altivec
        -mno-vsx
        # The ppc32 kernel keeps MSR[FP] clear for user mode and saves no
        # FPRs: every userspace payload must be soft-float.
        -msoft-float
        # Pin the SysV ppc32 IBM double-double ABI explicitly (it is already
        # the default for powerpc-unknown-elf); the TF-mode integer
        # conversions still need the ppc32 softfp archive.
        -mabi=ibmlongdouble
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
        "-target powerpc-unknown-elf -m32 -mbig-endian -mno-altivec -mno-vsx")
set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-target powerpc-linux-gnu -m32 -mbig-endian -fuse-ld=lld -no-pie -nostdlib -nostartfiles -nodefaultlibs -static"
)
set(CMAKE_SHARED_LINKER_FLAGS_INIT
        "-target powerpc-linux-gnu -m32 -mbig-endian -fuse-ld=lld -no-pie")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
