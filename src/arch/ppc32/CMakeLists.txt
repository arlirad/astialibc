set(ASTIA_LIBC_ARCH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/process/setjmp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/process/signal_trampoline.c
    ${CMAKE_CURRENT_SOURCE_DIR}/raw_syscall.S
    PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include/arch/ppc32 PARENT_SCOPE)

set(ASTIA_LIBC_ARCH_CRT0 ${CMAKE_CURRENT_SOURCE_DIR}/crt0.S PARENT_SCOPE)

# ppc32 DSO links need the target triple and lld.  The bare-metal
# powerpc-unknown-elf driver delegates linking to the host GCC, so the link
# runs under the Linux triple where clang invokes ld.lld directly
# (elf32ppclinux emulation); the objects are the same big-endian SysV ppc32
# ELF either way, with e_flags 0.
set(ASTIA_LIBC_ARCH_LINK_TARGET
    -target powerpc-linux-gnu -m32 -mbig-endian -fuse-ld=lld -no-pie
    PARENT_SCOPE)

# Static images address TLS through r2, which the kernel sets to
# r13 + 0x7010 (r13 is the thread pointer, the TLS image starts at r13 + 16,
# and PowerPC TLS_TP_OFFSET is 0x7000), so local-exec avoids a
# __tls_get_addr call into a loader that does not exist.  libc.so keeps its
# own model.  r13 itself is untouched.
set(ASTIA_LIBC_ARCH_STATIC_TLS_MODEL -ftls-model=local-exec PARENT_SCOPE)
