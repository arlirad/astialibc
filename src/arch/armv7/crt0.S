/* astia userspace CRT0 (ARMv7 EABI): the kernel's startup frame sits at SP
   on entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush.  ARM PIC code reaches the GOT
   PC-relatively, so no global pointer has to be established here. */
    .syntax unified
    .text
    .global _start
    .type _start, %function
_start:
    mov     fp, #0              @ outermost frame: unwinding stops here
    ldr     r0, [sp]            @ argc
    add     r1, sp, #4          @ argv
    mov     r2, r1
1:
    ldr     r3, [r2], #4        @ envp = &argv[argc + 1]
    cmp     r3, #0
    bne     1b
    ldr     r3, =environ
    str     r2, [r3]            @ POSIX libc global environment pointer
    bl      main
    bl      exit
    udf     #0                  @ exit does not return
    .size _start, .-_start
