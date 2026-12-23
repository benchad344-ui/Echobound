SECTIONS {
  . = 0x086E0000;
  .all : { *(.head) *(.text*) *(.rodata*) *(.data*) }
  /DISCARD/ : { *(.comment) *(.ARM*) *(.note*) }
  .bss : { *(.bss*) *(COMMON) }
  ASSERT(SIZEOF(.bss) == 0, "bss kullanilamaz")
  ASSERT(. < 0x08800000, "payload cok buyuk")
}
