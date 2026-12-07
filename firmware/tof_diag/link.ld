ENTRY(Reset_Handler)
MEMORY { FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 128K
 RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 36K }
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
 .isr_vector : { KEEP(*(.isr_vector)) } >FLASH
 .text : { *(.text*) *(.rodata*) . = ALIGN(4); } >FLASH
 .ARM.exidx : { *(.ARM.exidx*) } >FLASH
 .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } >RAM AT>FLASH
 _sidata = LOADADDR(.data);
 .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; KEEP(*(.status)) *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } >RAM
 /DISCARD/ : { *(.comment) *(.note*) }
 ASSERT(_ebss <= _estack-6144,"Less than 6KB stack headroom")
 ASSERT(SIZEOF(.data) == 0,"status must stay at 0x20000000")
}
