OUTPUT_ARCH("riscv")
ENTRY(_start)
SECTIONS {
 . = 0x1000;
 .text.init : { KEEP(*(.text.init)) }
 .text : { *(.text .text.*) }
 .rodata : { *(.rodata .rodata.* .srodata*) }
 .data : { *(.data .data.* .sdata* .tohost) }
 .bss : { *(.bss .bss.* .sbss* COMMON) }
 _end = .;
 ASSERT(_start == 0x1000, "Bad entry")
 ASSERT(_end <= 0x2800, "Boot image overlaps stack")
}
