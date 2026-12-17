/* MIPS N64 raw six-argument trap.  The N64 ABI passes integer arguments in
   $4-$11, so all six arguments and the number are already in registers:
   the number moves from $4 to $2 and a0-a5 from $5-$10 to $4-$9.  The
   result comes back in $2 (negative errno on failure). */
    .text
    .globl __astia_raw6
    .type __astia_raw6, @function
__astia_raw6:
    # on entry: $4 = nr, $5-$10 = a0-a5
    move    $2, $4
    move    $4, $5
    move    $5, $6
    move    $6, $7
    move    $7, $8
    move    $8, $9
    move    $9, $10
    syscall
    jr      $ra
    nop
    .size __astia_raw6, .-__astia_raw6
