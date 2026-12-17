/* astia userspace CRT0 (ppc64, ELFv2, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL - and the kernel
   enters at the ELFv2 global entry point with r12 = _start.  Establish the
   TOC from r12 (user images live above 4 GiB, so absolute addressing is out),
   unpack the frame into main's arguments, publish environ through the TOC,
   and leave through libc exit() so atexit handlers run and the stdio streams
   flush. */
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

    bl main

    bl exit

1:  b 1b                /* exit does not return */
    .size _start, .-_start
