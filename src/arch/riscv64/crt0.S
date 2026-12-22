/* astia userspace CRT0 (riscv64): the kernel's startup frame sits at sp on
   entry - argc, argv[], NULL, envp[], NULL, auxv...  Unpack it into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush. */
    .text
    .globl _start
    .type _start, @function
_start:
    /* Establish the small-data base before anything relaxed uses it. */
    .option push
    .option norelax
    la      gp, __global_pointer$
    .option pop

    mv      s0, zero           /* outermost frame: unwinding stops here */
    mv      ra, zero

    ld      a0, 0(sp)          /* argc */
    addi    a1, sp, 8          /* argv */
    slli    t0, a0, 3
    add     a2, a1, t0        /* &argv[argc] */
    addi    a2, a2, 8         /* envp */

    la      t0, environ
    sd      a2, 0(t0)          /* POSIX libc global environment pointer */

    /* The kernel hands over a 16-byte aligned startup frame. */
    call    main
    call    exit
    unimp                     /* exit does not return */
    .size _start, .-_start
