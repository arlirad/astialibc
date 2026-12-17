/* astia userspace CRT0 (i686): the kernel's startup frame sits at SP on
   entry - argc, argv[], NULL, envp[], NULL.  Unpack the frame into main's
   arguments, publish environ, and leave through libc exit() so atexit
   handlers run and the stdio streams flush.

   The image is a PIE, so the GOT base must be established in %ebx before
   any GOT- or PLT-relative access, and environ is stored through the GOT:
   a direct absolute store is a text relocation at best and, when a copy
   relocation defines environ, an unrelocated absolute address at worst. */
    .text
    .globl _start
    .type _start, @function
_start:
    xor     %ebp, %ebp          # outermost frame: unwinding stops here
    call    1f
1:
    popl    %ebx
    addl    $_GLOBAL_OFFSET_TABLE_+[.-1b], %ebx
    movl    0(%esp), %eax       # argc
    leal    4(%esp), %ecx       # argv
    movl    %ecx, %edx
2:
    movl    (%edx), %esi        # envp = &argv[argc + 1]
    addl    $4, %edx
    testl   %esi, %esi
    jne     2b
    movl    environ@GOT(%ebx), %esi # address of the global environ pointer
    movl    %edx, (%esi)        # POSIX libc global environment pointer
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
