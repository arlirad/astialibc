/* astia userspace CRT0 (MIPS O32, big endian Malta and little endian PSP):
   the kernel's startup frame sits at SP on entry - argc, argv[], NULL,
   envp[], NULL.  Establish $gp for the PIC objects linked into the image,
   unpack the frame into main's arguments, publish environ, and leave
   through libc exit() so atexit handlers run and the stdio streams flush. */
    .text
    /* This entry code establishes $gp with absolute %hi/%lo and then calls
       through $25, so it must not be assembled in abicalls mode: there
       `la $gp, _gp` becomes a self-referential GOT load.  Pin the file to
       the non-PIC expansion instead of relying on the command line. */
    .option pic0
    .globl _start
    .type _start, @function
_start:
    move    $fp, $0                 # outermost frame: unwinding stops here
    la      $gp, _gp                # static, non-PIE image: $gp is an address
    lw      $a0, 0($sp)             # argc
    addiu   $a1, $sp, 4             # argv
    sll     $t0, $a0, 2
    addu    $a2, $a1, $t0
    addiu   $a2, $a2, 4             # envp = &argv[argc + 1]
    lw      $t0, %got(environ)($gp)
    sw      $a2, 0($t0)             # POSIX libc global environment pointer
    la      $t9, main
    jalr    $t9
    nop
    move    $a0, $v0
    la      $t9, exit
    jalr    $t9
    nop
    break   0                      # exit does not return
    .size _start, .-_start
