/* i686 raw six-argument trap.  The kernel reads the arguments from the
   saved interrupt frame: eax = number, ebx/ecx/edx/esi/edi/ebp = a0-a5,
   result in eax (negative errno on failure).  The C ABI passes everything
   on the stack, so the shim loads the registers and keeps the caller's
   callee-saved ones. */
    .text
    .globl __astia_raw6
    .type __astia_raw6, @function
__astia_raw6:
    pushl   %ebp
    pushl   %edi
    pushl   %esi
    pushl   %ebx
    # 16 bytes pushed: nr at 20(%esp), a0-a5 at 24..44(%esp)
    movl    20(%esp), %eax
    movl    24(%esp), %ebx
    movl    28(%esp), %ecx
    movl    32(%esp), %edx
    movl    36(%esp), %esi
    movl    40(%esp), %edi
    movl    44(%esp), %ebp
    int     $0x80
    popl    %ebx
    popl    %esi
    popl    %edi
    popl    %ebp
    ret
    .size __astia_raw6, .-__astia_raw6
