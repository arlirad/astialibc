/* astia userspace CRT0 (SPARC V8): the kernel's startup frame sits at SP on
   entry - argc, argv[], NULL, envp[], NULL.  Open a register window for
   main, unpack the frame, publish environ, and leave through libc exit() so
   atexit handlers run and the stdio streams flush. */
    .section .text
    .align 4
    .global _start
    .type _start, @function
_start:
    save    %sp, -96, %sp        ! window for main's frame
    ld      [%fp], %o0          ! argc
    add     %fp, 4, %o1         ! argv
    mov     %o1, %o2
1:
    ld      [%o2], %g1          ! envp = &argv[argc + 1]
    add     %o2, 4, %o2
    tst     %g1
    bne     1b
    nop
    sethi   %hi(environ), %g1   ! POSIX libc global environment pointer
    or      %g1, %lo(environ), %g1
    st      %o2, [%g1]
    call    main
    nop
    call    exit
    nop
    ta      0
    .size _start, .-_start
