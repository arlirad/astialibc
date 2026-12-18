/* astia userspace CRT0 (ppc64, ELFv2, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL - and the kernel
   enters at the ELFv2 global entry point with r12 = _start.  Establish the
   TOC from r12 (user images live above 4 GiB, so absolute addressing is out),
   unpack the frame into main's arguments, publish environ through the TOC,
   run the linker-provided constructors, and leave through libc exit() so
   atexit handlers (including the .fini_array walker) run and the stdio
   streams flush. */
    .abiversion 2
    .text
    .globl _start
    .type _start, @function
_start:
.Lfunc_gep0:
    addis 2, 12, .TOC.-.Lfunc_gep0@ha
    addi 2, 2, .TOC.-.Lfunc_gep0@l
.Lfunc_lep0:
    .localentry _start, .Lfunc_lep0-.Lfunc_gep0

    mflr 0
    stdu 1, -32(1)
    std 0, 16(1)        /* our own frame's LR slot; 48(1) is startup argv[1] */

    ld 3, 32(1)         /* argc */
    addi 4, 1, 40       /* argv */
    sldi 5, 3, 3
    add 5, 5, 4
    addi 5, 5, 8        /* envp = &argv[argc + 1] */

    addis 6, 2, environ@toc@ha
    addi 6, 6, environ@toc@l
    std 5, 0(6)         /* POSIX libc global environment pointer */

    bl __astia_run_init_array

    addis 3, 2, __astia_run_fini_array@toc@ha
    addi 3, 3, __astia_run_fini_array@toc@l
    bl atexit

    bl main

    bl exit

1:  b 1b                /* exit does not return */
    .size _start, .-_start

/* Walk this executable's linker-provided init/fini arrays.  The walker lives
   in crt0, not libc: the array bounds are absolute linker symbols of the
   executable, and a shared libc.so cannot reference them. */
    .globl __astia_run_init_array
    .type __astia_run_init_array, @function
__astia_run_init_array:
    mflr 0
    std 0, 16(1)
    stdu 1, -48(1)
    std 30, 32(1)
    std 31, 40(1)

    addis 30, 2, __preinit_array_start@toc@ha
    addi 30, 30, __preinit_array_start@toc@l
    addis 31, 2, __preinit_array_end@toc@ha
    addi 31, 31, __preinit_array_end@toc@l
1:  cmpld 30, 31
    bge 2f
    ld 12, 0(30)
    mtctr 12
    bctrl
    addi 30, 30, 8
    b 1b

2:  addis 30, 2, __init_array_start@toc@ha
    addi 30, 30, __init_array_start@toc@l
    addis 31, 2, __init_array_end@toc@ha
    addi 31, 31, __init_array_end@toc@l
3:  cmpld 30, 31
    bge 4f
    ld 12, 0(30)
    mtctr 12
    bctrl
    addi 30, 30, 8
    b 3b

4:  ld 30, 32(1)
    ld 31, 40(1)
    addi 1, 1, 48
    ld 0, 16(1)
    mtlr 0
    blr
    .size __astia_run_init_array, .-__astia_run_init_array

    .globl __astia_run_fini_array
    .type __astia_run_fini_array, @function
__astia_run_fini_array:
    mflr 0
    std 0, 16(1)
    stdu 1, -48(1)
    std 30, 32(1)
    std 31, 40(1)

    addis 30, 2, __fini_array_start@toc@ha
    addi 30, 30, __fini_array_start@toc@l
    addis 31, 2, __fini_array_end@toc@ha
    addi 31, 31, __fini_array_end@toc@l
1:  cmpld 30, 31
    bge 2f
    ld 12, 0(30)
    mtctr 12
    bctrl
    addi 30, 30, 8
    b 1b

2:  ld 30, 32(1)
    ld 31, 40(1)
    addi 1, 1, 48
    ld 0, 16(1)
    mtlr 0
    blr
    .size __astia_run_fini_array, .-__astia_run_fini_array
