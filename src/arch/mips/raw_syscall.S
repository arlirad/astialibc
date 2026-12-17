/* MIPS O32 raw six-argument trap.  The first four arguments travel in
   $4-$7; the O32 ABI puts the fifth and sixth in the caller's stack argument
   slots, which this shim rewrites for the kernel.  The number goes in $2 and
   the result comes back there (negative errno on failure). */
    .text
    .globl __astia_raw6
    .type __astia_raw6, @function
__astia_raw6:
    # on entry: $4 = nr, $5-$7 = a0-a2, 16($sp) = a3, 20($sp) = a4, 24($sp) = a5
    move    $2, $4
    move    $4, $5
    move    $5, $6
    move    $6, $7
    lw      $7, 16($sp)
    lw      $8, 20($sp)
    lw      $9, 24($sp)
    sw      $8, 16($sp)
    sw      $9, 20($sp)
    syscall
    jr      $ra
    nop
    .size __astia_raw6, .-__astia_raw6
