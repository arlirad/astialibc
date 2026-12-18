/* ppc32 raw six-argument trap.  The C wrapper passes nr in r3 and a0-a5 in
   r4-r9; the kernel ABI wants the number in r0 and the arguments in r3-r8.
   The moves run from the lowest destination upward so no source register is
   overwritten before it is read.  The result comes back in r3 (negative
   errno on failure); the kernel restores every other register, including r2
   (the thread pointer) and CR. */
    .text
    .globl __astia_raw6
    .type __astia_raw6, @function
__astia_raw6:
    mr 0, 3
    mr 3, 4
    mr 4, 5
    mr 5, 6
    mr 6, 7
    mr 7, 8
    mr 8, 9
    sc
    blr
    .size __astia_raw6, .-__astia_raw6
