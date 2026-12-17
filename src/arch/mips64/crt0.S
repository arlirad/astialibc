/* astia userspace CRT0 (MIPS N64, big endian): the kernel's startup frame
   sits at SP on entry - argc, argv[], NULL, envp[], NULL.  Establish $gp for
   the static image, unpack the frame into main's arguments, publish
   environ, and leave through libc exit() so atexit handlers run and the
   stdio streams flush.  N64 is LP64: every frame slot is 8 bytes. */
    .text
    .globl _start
    .type _start, @function
_start:
    move    $fp, $0             # outermost frame: unwinding stops here
    lui     $gp, %hi(_gp)        # static, non-PIE image: $gp is an address
    daddiu  $gp, $gp, %lo(_gp)
    ld      $a0, 0($sp)         # argc
    daddiu  $a1, $sp, 8         # argv
    dsll    $t0, $a0, 3
    daddu   $a2, $a1, $t0
    daddiu  $a2, $a2, 8         # envp = &argv[argc + 1]

    dla     $t0, environ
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
