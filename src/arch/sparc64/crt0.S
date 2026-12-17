/* astia userspace CRT0 (SPARC V9): the kernel's startup frame sits at SP on
   entry - argc, argv[], NULL, envp[], NULL.  Open a register window for
   main, unpack the 8-byte frame slots, publish environ, and leave through
   libc exit() so atexit handlers run and the stdio streams flush. */
    .section .text
    .align 4
    .global _start
    .type _start, @function
_start:
    save    %sp, -176, %sp       ! V9 frame: 16 saved registers + 6 args
    ! The V9 entry stack is biased by 2047: the kernel passes
    ! %sp = argc_addr - 2047, so the startup frame starts at %fp + 0x7ff.
    add     %fp, 0x7ff, %o1
    ldx     [%o1], %o0          ! argc
    add     %o1, 8, %o1         ! argv
    mov     %o1, %o2
1:
    ldx     [%o2], %g1          ! envp = &argv[argc + 1]
    add     %o2, 8, %o2
    tst     %g1
    bne     1b
    nop
    sethi   %hi(environ), %g1   ! POSIX libc global environment pointer
    or      %g1, %lo(environ), %g1
    stx     %o2, [%g1]
    call    main
    nop
    call    exit
    nop
    ta      0
    .size _start, .-_start
