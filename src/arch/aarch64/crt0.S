/* astia userspace CRT0 (AArch64): the kernel's startup frame sits at SP on
   entry — argc, argv[], NULL, envp[], NULL, auxv...  Unpack it into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush. */
    .text
    .extern environ
    .globl _start
    .type _start, %function
_start:
    mov     x29, xzr            // outermost frame: unwinding stops here
    ldr     x0, [sp]            // argc
    add     x1, sp, #8          // argv
    add     x2, x1, x0, lsl #3  // &argv[argc] (the NULL terminator)
    add     x2, x2, #8          // envp

    adrp    x3, :got:environ
    ldr     x3, [x3, :got_lo12:environ]
    str     x2, [x3]            // POSIX libc global environment pointer

    // The kernel hands over a 16-byte aligned startup frame.
    bl      main
    bl      exit
    brk     #0                  // exit does not return
    .size _start, .-_start
