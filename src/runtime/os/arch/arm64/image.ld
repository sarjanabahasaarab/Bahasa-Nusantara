/* SPDX-License-Identifier: Apache-2.0 */
OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_image_start)
SECTIONS {
 . = 0x40080000;
 _image_start = .;

 /* Keep executable code on its own page-aligned range. */
 .text : ALIGN(0x1000) {
  _text_start = .;
  KEEP(*(.text.boot.header))
  *(.text.boot)
  *(.text*)
  . = ALIGN(0x1000);
  _text_end = .;
 }

 /* Read-only constants never share a page with writable data. */
 .rodata : ALIGN(0x1000) {
  _rodata_start = .;
  *(.rodata*)
  . = ALIGN(0x1000);
  _rodata_end = .;
 }

 .data : ALIGN(0x1000) {
  _data_start = .;
  *(.data*)
  . = ALIGN(0x1000);
  _data_end = .;
 }

 .bss (NOLOAD) : ALIGN(0x1000) {
  _bss_start = .;
  *(.bss.stack)
  *(.bss*)
  *(COMMON)
  . = ALIGN(0x1000);
  _bss_end = .;
 }

 . = ALIGN(0x1000);
 _image_end = .;
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
