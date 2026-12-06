/* SPDX-License-Identifier: Apache-2.0 */
OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_image_start)
SECTIONS {
 . = 0x40080000;
 _image_start = .;

 /* Executable kernel text occupies dedicated, page-aligned pages. */
 .text : ALIGN(0x1000) {
  _text_start = .;
  KEEP(*(.text.boot.header))
  *(.text.boot)
  *(.text*)
  . = ALIGN(0x1000);
  _text_end = .;
 }

 /* Constants are read-only and never share pages with writable sections. */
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

 /* Keep the active exception/boot stack outside the general BSS range so
  * the manifest can map it independently as writable and non-executable. */
 .stack (NOLOAD) : ALIGN(0x1000) {
  _stack_start = .;
  KEEP(*(.bss.stack))
  . = ALIGN(0x1000);
  _stack_end = .;
 }

 .bss (NOLOAD) : ALIGN(0x1000) {
  _bss_start = .;
  *(.bss*)
  *(COMMON)
  . = ALIGN(0x1000);
  _bss_end = .;
 }

 . = ALIGN(0x1000);
 _image_end = .;
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
