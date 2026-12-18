/* astia userspace CRT0 (ppc64, ELFv2, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL - and the kernel
   enters at the ELFv2 global entry point with r12 = _start.  Establish the
   TOC from r12, keep argc/argv/envp in nonvolatile registers across the
   constructor walkers, publish environ, run the linker-provided arrays, and
   leave through libc exit() so atexit handlers (including the .fini_array
   walker) run and the stdio streams flush.

   There is no DT_INIT/DT_FINI handling: the ppc64 toolchain emits no .init or
   .fini sections, so the linker arrays are the whole story. */
    .abiversion 2
    .text
    .globl _start
    .type _start, @function
_start:
.Lstart_gep:
    addis 2, 12, .TOC.-.Lstart_gep@ha
    addi 2, 2, .TOC.-.Lstart_gep@l
.Lstart_lep:
    .localentry _start, .Lstart_lep-.Lstart_gep

    mflr 0
    stdu 1, -32(1)
    std 0, 16(1)

    /* Nonvolatile across the constructor walkers and main:
       r29 argc, r30 argv, r31 envp. */
    ld 29, 32(1)        /* argc */
    addi 30, 1, 40      /* argv */
    sldi 0, 29, 3
    add 31, 30, 0
    addi 31, 31, 8      /* envp = &argv[argc + 1] */

    addis 6, 2, environ@toc@ha
    addi 6, 6, environ@toc@l
    std 31, 0(6)        /* POSIX libc global environment pointer */

    /* Register the fini walker before running constructors: a constructor
       that exits must still run destructors, and handlers a constructor
       registers through atexit must run before .fini_array. */
    addis 3, 2, __astia_run_fini_array@toc@ha
    addi 3, 3, __astia_run_fini_array@toc@l
    bl atexit

    bl __astia_run_init_array

    mr 3, 29
    mr 4, 30
    mr 5, 31
    bl main

    bl exit

1:  b 1b                /* exit does not return */
    .size _start, .-_start

/* Walk this executable's linker-provided init arrays.  The walkers live in
   crt0, not libc: the array bounds are absolute linker symbols of the
   executable, and a shared libc.so cannot reference them.  The init walker
   passes (argc, argv, envp) to every constructor, as the ABI specifies. */
    .globl __astia_run_init_array
    .type __astia_run_init_array, @function
__astia_run_init_array:
.Linit_gep:
    addis 2, 12, .TOC.-.Linit_gep@ha
    addi 2, 2, .TOC.-.Linit_gep@l
.Linit_lep:
    .localentry __astia_run_init_array, .Linit_lep-.Linit_gep
    mflr 0
    std 0, 16(1)
    stdu 1, -48(1)
    std 27, 32(1)
    std 28, 40(1)

    addis 27, 2, __preinit_array_start@toc@ha
    addi 27, 27, __preinit_array_start@toc@l
    addis 28, 2, __preinit_array_end@toc@ha
    addi 28, 28, __preinit_array_end@toc@l
1:  cmpld 27, 28
    bge 2f
    mr 3, 29
    mr 4, 30
    mr 5, 31
    ld 12, 0(27)
    mtctr 12
    bctrl
    addi 27, 27, 8
    b 1b

2:  addis 27, 2, __init_array_start@toc@ha
    addi 27, 27, __init_array_start@toc@l
    addis 28, 2, __init_array_end@toc@ha
    addi 28, 28, __init_array_end@toc@l
3:  cmpld 27, 28
    bge 4f
    mr 3, 29
    mr 4, 30
    mr 5, 31
    ld 12, 0(27)
    mtctr 12
    bctrl
    addi 27, 27, 8
    b 3b

4:  ld 27, 32(1)
    ld 28, 40(1)
    addi 1, 1, 48
    ld 0, 16(1)
    mtlr 0
    blr
    .size __astia_run_init_array, .-__astia_run_init_array

/* Destructors run in reverse order of construction.  No arguments. */
    .globl __astia_run_fini_array
    .type __astia_run_fini_array, @function
__astia_run_fini_array:
.Lfini_gep:
    addis 2, 12, .TOC.-.Lfini_gep@ha
    addi 2, 2, .TOC.-.Lfini_gep@l
.Lfini_lep:
    .localentry __astia_run_fini_array, .Lfini_lep-.Lfini_gep
    mflr 0
    std 0, 16(1)
    stdu 1, -48(1)
    std 27, 32(1)
    std 28, 40(1)

    addis 27, 2, __fini_array_end@toc@ha
    addi 27, 27, __fini_array_end@toc@l
    addi 27, 27, -8
    addis 28, 2, __fini_array_start@toc@ha
    addi 28, 28, __fini_array_start@toc@l
1: cmpld 27, 28
    blt 2f
    ld 12, 0(27)
    mtctr 12
    bctrl
    addi 27, 27, -8
    b 1b

2:  ld 27, 32(1)
    ld 28, 40(1)
    addi 1, 1, 48
    ld 0, 16(1)
    mtlr 0
    blr
    .size __astia_run_fini_array, .-__astia_run_fini_array
