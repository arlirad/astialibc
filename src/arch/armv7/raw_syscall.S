/* ARM EABI raw six-argument trap.  The first four arguments travel in
   r0-r3; the EABI puts the fifth and sixth in the caller's stack argument
   slots, which this shim rewrites for the kernel.  The number goes in r7
   and the result comes back in r0 (negative errno on failure).

   r7 is callee-saved under AAPCS, but the trap ABI needs it for the call
   number.  Save it (with lr) so a caller that keeps a live value in r7
   across a syscall wrapper still sees that value afterwards. */
    .syntax unified
    .text
    .global __astia_raw6
    .type __astia_raw6, %function
__astia_raw6:
    @ on entry: r0 = nr, r1-r3 = a0-a2, [sp] = a3, [sp+4] = a4, [sp+8] = a5
    push    {r7, lr}
    mov     r7, r0
    mov     r0, r1
    mov     r1, r2
    mov     r2, r3
    ldr     r3, [sp, #8]
    ldr     r12, [sp, #12]
    str     r12, [sp, #8]
    ldr     r12, [sp, #16]
    str     r12, [sp, #12]
    svc     #0
    pop     {r7, lr}
    bx      lr
    .size __astia_raw6, .-__astia_raw6
