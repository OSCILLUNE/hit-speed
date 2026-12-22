ENTRY(start)
SECTIONS {
 . = 0x80010000;
 .text : { *(.text.start) *(.text .text.*) }
 .rodata : { *(.rodata .rodata.*) }
 .data : { *(.data .data.*) *(.sdata .sdata.*) }
 .bss (NOLOAD) : ALIGN(4) { __bss_start = .; *(.bss .bss.*) *(COMMON) . = ALIGN(4); __bss_end = .; }
 ASSERT(__bss_end < 0x801ec000, "PSX RAM budget exceeded")
 /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.pdr) *(.comment) *(.mdebug.*) *(.gnu.attributes) *(.eh_frame) *(.got) *(.note*) }
}
