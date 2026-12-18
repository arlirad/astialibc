/* astia userspace CRT0 (ARMv7 EABI): the kernel's startup frame sits at SP
   on entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush.  A PIE is loaded above its link
   address, so the address of environ is materialised PC-relatively: the
   literal holds environ - (load instruction + 8), a base-invariant offset
   that survives the load bias.  A plain `ldr r3, =environ` would leave the
   link-time address in the text literal and the store would land in the
   wrong page (SIGSEGV when it is RELRO). */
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
    ldr     r3, 2f
1:
    add     r3, pc, r3          @ r3 = &environ, adjusted for the load bias
    str     r2, [r3]            @ POSIX libc global environment pointer
    bl      main
    bl      exit
    udf     #0                  @ exit does not return
2:
    .word   environ - (1b + 8)
    .size _start, .-_start
