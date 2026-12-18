/* astia userspace CRT0 (ppc32, SysV ABI, big endian): the kernel's startup
   frame sits at SP on entry - argc, argv[], NULL, envp[], NULL - and the
   entry point is ordinary ppc32 code: no ELFv1 .opd function descriptor and
   no TOC pointer.

   TLS registers: the Astia thread pointer is r13 (TCB base, Variant I: the
   TCB header at r13 and the PT_TLS image at r13 + 16), and the kernel enters
   userspace with r2 = r13 + 0x7010, so clang's r2-based @tprel sequences
   resolve to the same variables (PowerPC TLS_TP_OFFSET = 0x7000).  Both
   registers are non-volatile and this file never writes either one; the
   non-PIC build keeps r2 out of codegen entirely, and clang's ppc32 PIC code
   uses r30 as its GOT base, so neither the archive nor libc.so needs r2 as a
   TOC.  Do not repurpose r13: it stays the kernel thread pointer.

   Establish a frame, keep the startup vector in r31, publish environ, run
   the linker-provided constructor arrays, and leave through libc exit() so
   atexit handlers (including the .fini_array walker) run and stdio flushes.
   There is no DT_INIT/DT_FINI handling: the linker arrays are the story. */
    .text
    .globl _start
    .type _start, @function
_start:
    mr 31, 1                /* startup vector; r31 survives every call */
    stwu 1, -16(1)          /* own frame: 16-byte aligned, 8-byte linkage */

    /* environ = envp = &argv[argc + 1] */
    lwz 3, 0(31)
    addi 4, 31, 4
    slwi 0, 3, 2
    add 5, 4, 0
    addi 5, 5, 4
    lis 6, environ@ha
    stw 5, environ@l(6)     /* POSIX libc global environment pointer */

    /* Register the fini walker before running constructors: a constructor
       that exits must still run destructors, and handlers a constructor
       registers through atexit run before .fini_array. */
    lis 3, __astia_run_fini_array@ha
    addi 3, 3, __astia_run_fini_array@l
    bl atexit

    bl __astia_run_init_array

    /* Recompute main's arguments: the constructor walk left the volatile
       registers undefined, and r31 still points at the startup vector. */
    lwz 3, 0(31)
    addi 4, 31, 4
    slwi 0, 3, 2
    add 5, 4, 0
    addi 5, 5, 4
    bl main

    bl exit
1:  b 1b                   /* exit does not return */
    .size _start, .-_start

/* Walk this executable's linker-provided init arrays.  The walkers live in
   crt0, not libc: the array bounds are absolute linker symbols of the
   executable, and a shared libc.so cannot reference them.  Constructors
   receive (argc, argv, envp), read back from the startup vector in r31 that
   every callee preserves.

   Standard ppc32 prologue: the caller's LR slot is 4(old SP); r14/r15 hold
   the cursor and end across constructor calls. */
    .globl __astia_run_init_array
    .type __astia_run_init_array, @function
__astia_run_init_array:
    mflr 0
    stwu 1, -32(1)
    stw 0, 36(1)
    stw 14, 8(1)
    stw 15, 12(1)

    lis 14, __preinit_array_start@ha
    addi 14, 14, __preinit_array_start@l
    lis 15, __preinit_array_end@ha
    addi 15, 15, __preinit_array_end@l
1:  cmplw 14, 15
    bge 2f
    lwz 0, 0(14)
    mtctr 0
    lwz 3, 0(31)
    addi 4, 31, 4
    slwi 0, 3, 2
    add 5, 4, 0
    addi 5, 5, 4
    bctrl
    addi 14, 14, 4
    b 1b

2:  lis 14, __init_array_start@ha
    addi 14, 14, __init_array_start@l
    lis 15, __init_array_end@ha
    addi 15, 15, __init_array_end@l
3:  cmplw 14, 15
    bge 4f
    lwz 0, 0(14)
    mtctr 0
    lwz 3, 0(31)
    addi 4, 31, 4
    slwi 0, 3, 2
    add 5, 4, 0
    addi 5, 5, 4
    bctrl
    addi 14, 14, 4
    b 3b

4:  lwz 14, 8(1)
    lwz 15, 12(1)
    addi 1, 1, 32
    lwz 0, 4(1)
    mtlr 0
    blr
    .size __astia_run_init_array, .-__astia_run_init_array

/* Destructors run in reverse order of construction and take no arguments. */
    .globl __astia_run_fini_array
    .type __astia_run_fini_array, @function
__astia_run_fini_array:
    mflr 0
    stwu 1, -32(1)
    stw 0, 36(1)
    stw 14, 8(1)
    stw 15, 12(1)

    lis 14, __fini_array_end@ha
    addi 14, 14, __fini_array_end@l
    addi 14, 14, -4
    lis 15, __fini_array_start@ha
    addi 15, 15, __fini_array_start@l
1:  cmplw 14, 15
    blt 2f
    lwz 0, 0(14)
    mtctr 0
    bctrl
    addi 14, 14, -4
    b 1b

2:  lwz 14, 8(1)
    lwz 15, 12(1)
    addi 1, 1, 32
    lwz 0, 4(1)
    mtlr 0
    blr
    .size __astia_run_fini_array, .-__astia_run_fini_array
