/* SPDX-License-Identifier: Apache-2.0 */
ENTRY(_start)
PHDRS
{
  init_image PT_LOAD FLAGS(5);
}
SECTIONS
{
  . = 0x00400000;
  .text : ALIGN(16)
  {
    *(.text.start)
    *(.text .text.*)
    *(.rodata .rodata.*)
  } :init_image
  /DISCARD/ :
  {
    *(.comment)
    *(.note*)
    *(.eh_frame*)
    *(.data*)
    *(.bss*)
  }
}
