/* Static executables for the PSP user window (0x08800000-0x09FFFFFF).  The
   PSP has no TLB, so the kernel loads each PT_LOAD at its link address.
   Text comes first so _start (crt0.o, first on the link line) sits at the
   window base; the ELF headers are not part of any segment.  The kernel
   places the stack and mmap area itself. */
ENTRY(_start)

SECTIONS
{
    . = 0x08800000;
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : ALIGN(16) { *(.data .data.*) *(.sdata .sdata.*) }
    .bss : ALIGN(16) { *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note.GNU-stack) }
}
