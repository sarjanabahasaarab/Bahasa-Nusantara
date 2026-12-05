/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Konfigurasi tampilan awal GRUB NUSANTARA OS.
 */
export function buatKonfigurasiGrubNusantara(): string {
  return [
    'set timeout=3',
    'set default=0',
    '',
    'serial --unit=0 --speed=115200',
    'terminal_input console serial',
    '',
    'if loadfont unicode; then',
    '    set gfxmode=auto',
    '    insmod all_video',
    '    insmod gfxterm',
    '    insmod jpeg',
    '    terminal_output gfxterm serial',
    '    if background_image --mode=center /boot/branding/nusantara-os-icon.jpg; then',
    '        true',
    '    fi',
    'else',
    '    terminal_output console serial',
    'fi',
    '',
    'menuentry "NUSANTARA OS (x86_64 Multiboot2 Kernel)" {',
    '    multiboot2 /boot/kernel.elf',
    '    boot',
    '}',
    '',
  ].join('\n');
}
