/* astia userspace CRT0 (ppc64, ELFv2, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame
   into main's arguments, publish environ, and leave through libc exit() so
   atexit handlers run and the stdio streams flush.  ELFv2 global entry points
   derive r2 (TOC) from r12, so each call loads the target into r12 first. */
    .abiversion 2
    .text
    .globl _start
    .type _start, @function
_start:
    mflr 0
    stdu 1, -32(1)
    std 0, 16(1)        /* our own frame's LR slot; 48(1) is startup argv[1] */

    ld 3, 32(1)         /* argc */
    addi 4, 1, 40       /* argv */
    sldi 5, 3, 3
    add 5, 5, 4
    addi 5, 5, 8        /* envp = &argv[argc + 1] */

    lis 6, environ@ha
    addi 6, 6, environ@l
    std 5, 0(6)         /* POSIX libc global environment pointer */

    lis 12, main@ha
    addi 12, 12, main@l
    mtctr 12
    bctrl

    lis 12, exit@ha
    addi 12, 12, exit@l
    mtctr 12
    bctrl

1:  b 1b                /* exit does not return */
    .size _start, .-_start
