/* ARM EABI raw six-argument trap.  The first four arguments travel in
   r0-r3; the EABI puts the fifth and sixth in the caller's stack argument
   slots, but the kernel trap ABI reads all six from r0-r5 (Linux ARM
   convention, number in r7).  The shim moves the two stacked arguments into
   r4/r5; the result comes back in r0 (negative errno on failure).

   r4, r5 and r7 are callee-saved under AAPCS but the trap ABI uses them, so
   save them (with lr) and restore them afterwards. */
    .syntax unified
    .text
    .global __astia_raw6
    .type __astia_raw6, %function
__astia_raw6:
    @ on entry: r0 = nr, r1-r3 = a0-a2, [sp] = a3, [sp+4] = a4, [sp+8] = a5
    push    {r4, r5, r7, lr}
    mov     r7, r0
    mov     r0, r1
    mov     r1, r2
    mov     r2, r3
    ldr     r3, [sp, #16]
    ldr     r4, [sp, #20]
    ldr     r5, [sp, #24]
    svc     #0
    pop     {r4, r5, r7, lr}
    bx      lr
    .size __astia_raw6, .-__astia_raw6
