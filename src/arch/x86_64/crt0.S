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

/* Walk this executable's linker-provided init/fini arrays.  The walker lives
   in crt0, not libc: __init_array_start and friends are absolute linker symbols
   of the executable, and a shared libc.so cannot reference them (the loader
   would have nothing to resolve them against). */
    .globl __astia_run_init_array
    .type __astia_run_init_array, @function
__astia_run_init_array:
    pushq   %rbx
    pushq   %r12
    subq    $8, %rsp                # keep the call sites 16-byte aligned
    leaq    __preinit_array_start(%rip), %rbx
    leaq    __preinit_array_end(%rip), %r12
1:  cmpq    %r12, %rbx
    jae     2f
    call    *(%rbx)                 # constructors may clobber caller-saved regs
    addq    $8, %rbx
    jmp     1b
2:  leaq    __init_array_start(%rip), %rbx
    leaq    __init_array_end(%rip), %r12
3:  cmpq    %r12, %rbx
    jae     4f
    call    *(%rbx)
    addq    $8, %rbx
    jmp     3b
4:  addq    $8, %rsp
    popq    %r12
    popq    %rbx
    ret
    .size __astia_run_init_array, .-__astia_run_init_array

    .globl __astia_run_fini_array
    .type __astia_run_fini_array, @function
__astia_run_fini_array:
    pushq   %rbx
    pushq   %r12
    subq    $8, %rsp
    leaq    __fini_array_end(%rip), %rbx
    leaq    __fini_array_start(%rip), %r12
1:  cmpq    %r12, %rbx
    jbe     2f
    subq    $8, %rbx
    call    *(%rbx)
    jmp     1b
2:  addq    $8, %rsp
    popq    %r12
    popq    %rbx
    ret
    .size __astia_run_fini_array, .-__astia_run_fini_array

    .section .note.GNU-stack,"",@progbits
