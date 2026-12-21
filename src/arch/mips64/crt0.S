/* astia userspace CRT0 (MIPS N64, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL.  Establish $gp
   from the runtime entry (so PIE payloads work), unpack the frame into
   main's arguments, publish environ, and leave through libc exit() so
   atexit handlers run and the stdio streams flush.  N64 is LP64: every
   frame slot is 8 bytes. */
    .text
    .globl _start
    .type _start, @function
_start:
    # Derive $gp from the runtime entry: a link-time absolute $gp is only
    # valid for a static image running at its link address, and faults on
    # the first GOT access when a PIE payload is loaded at 0x400000.  This
    # is the canonical _gp_disp expansion ($25 = entry, set by the kernel or
    # loader), placed first so $25 is the address of the sequence.
    lui     $gp, %hi(_gp_disp)
    daddiu  $gp, $gp, %lo(_gp_disp)
    daddu   $gp, $gp, $25

    move    $fp, $0             # outermost frame: unwinding stops here

    ld      $a0, 0($sp)         # argc
    daddiu  $a1, $sp, 8         # argv
    dsll    $t0, $a0, 3
    daddu   $a2, $a1, $t0
    daddiu  $a2, $a2, 8         # envp = &argv[argc + 1]

    # environ lives in libc.so: a local GOT access (GOT_DISP) gets no dynamic
    # relocation and stays null in a PIE.  Go through a global GOT entry.
    ld      $t0, %call16(environ)($gp)
    sd      $a2, 0($t0)         # POSIX libc global environment pointer

    dla     $t9, main
    jalr    $t9
    nop

    move    $a0, $v0
    dla     $t9, exit
    jalr    $t9
    nop
    break   0                  # exit does not return
    .size _start, .-_start
