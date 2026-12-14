OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_image_start)
SECTIONS {
  . = 0x40080000;
  _image_start = .;
  .text : ALIGN(0x1000) {
    KEEP(*(.text.boot.header))
    *(.text*)
    . = ALIGN(0x1000);
  }
  .rodata : ALIGN(0x1000) {
    *(.rodata*)
    . = ALIGN(0x1000);
  }
  .data : ALIGN(0x1000) {
    *(.data*)
    . = ALIGN(0x1000);
  }
  .stack (NOLOAD) : ALIGN(0x1000) {
    KEEP(*(.bss.stack))
    . = ALIGN(0x1000);
  }
  .bss (NOLOAD) : ALIGN(0x1000) {
    __bss_start = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(0x1000);
    __bss_end = .;
  }
  . = ALIGN(0x1000);
  _image_end = .;
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
