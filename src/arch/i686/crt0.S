/* astia userspace CRT0 (i686): the kernel's startup frame sits at SP on
   entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush. */
    .text
    .globl _start
    .type _start, @function
_start:
    xor     %ebp, %ebp          # outermost frame: unwinding stops here
    movl    0(%esp), %eax       # argc
    leal    4(%esp), %ecx       # argv
    movl    %ecx, %edx
1:
    movl    (%edx), %ebx        # envp = &argv[argc + 1]
    addl    $4, %edx
    testl   %ebx, %ebx
    jne     1b
    movl    %edx, environ       # POSIX libc global environment pointer
    andl    $-16, %esp          # 16-byte alignment at the calls
    pushl   %edx
    pushl   %ecx
    pushl   %eax
    call    main@PLT
    addl    $12, %esp
    pushl   %eax
    call    exit@PLT
    hlt                         # exit does not return
    .size _start, .-_start
