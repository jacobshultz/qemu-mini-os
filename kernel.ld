MEMORY {
  dram_space  (rwx) : ORIGIN = 0x80000000, LENGTH = 64M
  disk_space (rx)  : ORIGIN = 0x84000000, LENGTH = 64M
}

SECTIONS
{
  .disk 0x84000000 : {
    _prog_a_start = .;
    a.o(.text .rodata)
    _prog_a_end = .;
    . = 0x100000;
    _prog_b_start = .;
    b.o(.text .rodata)
    _prog_b_end = .;
  } > disk_space

  .text 0x80100000: { 
    boot.o(.text)
    *(.text)
  } > dram_space

  .data : {
    *(.data)
  } > dram_space

  .bss : {
    *(.bss)
  } > dram_space

  .rodata : {
    *(.rodata)
  } > dram_space
}