# astia userspace CRT0 (x86_64): the kernel's startup frame sits at %rsp
# on entry — argc, argv[], NULL, envp[], NULL.  Unpack it into main()'s
# arguments, run main, and leave through libc exit() so atexit handlers
# run and the stdio streams flush.
    .text
    .extern environ
    .globl _start
    .type _start, @function
_start:
    xor     %rbp, %rbp              # outermost frame: unwinding stops here
    movq    (%rsp), %rbx            # argc
    leaq    8(%rsp), %r12           # argv
    leaq    16(%rsp,%rbx,8), %r13   # envp = &argv[argc + 1]
    movq    environ@GOTPCREL(%rip), %rax   # GOT form: a PIE gets a GLOB_DAT
    movq    %r13, (%rax)                   # POSIX libc global environment pointer
    and     $-16, %rsp              # SysV: 16-byte alignment at the call

    call    __astia_run_init_array  # .preinit_array then .init_array
    movq    __astia_run_fini_array@GOTPCREL(%rip), %rdi
    call    atexit                  # run .fini_array on the way out

    movq    %rbx, %rdi              # argc
    movq    %r12, %rsi              # argv
    movq    %r13, %rdx              # envp
    call    main
    movl    %eax, %edi
    call    exit
    hlt                             # exit does not return
    .size _start, .-_start

    .section .note.GNU-stack,"",@progbits
