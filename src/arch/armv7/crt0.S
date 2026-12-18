/* astia userspace CRT0 (ARMv7 EABI): the kernel's startup frame sits at SP
   on entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush.  A PIE is loaded above its link
   address, so the GOT base is established first and environ is stored
   through its GOT entry: a direct absolute store is a text relocation at
   best and, when a copy relocation defines environ, an unrelocated
   absolute address at worst (SIGSEGV at the non-zero load base). */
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
    ldr     r3, .Lgot
.LPIC:
    add     r3, pc, r3          @ r3 = GOT base
    ldr     r4, .Lenv
    ldr     r3, [r3, r4]        @ r3 = &environ, as relocated by the loader
    str     r2, [r3]           @ POSIX libc global environment pointer
    bl      main
    bl      exit
    udf     #0                  @ exit does not return
.Lgot:
    .word   _GLOBAL_OFFSET_TABLE_ - (.LPIC + 8)
.Lenv:
    .word   environ(GOT)
    .size _start, .-_start
