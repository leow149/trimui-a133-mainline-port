ENTRY(_start)
SECTIONS {
	. = 0x4000;
	.text : { KEEP(*(.text.start)) *(.text*) }
	.rodata : { *(.rodata*) }
	.data : { *(.data*) *(.sdata*) . = ALIGN(4); }
	__bss_start = .;
	.bss : { *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); }
	__bss_end = .;
	ASSERT(. < 0x12000, "too big")
	/DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
