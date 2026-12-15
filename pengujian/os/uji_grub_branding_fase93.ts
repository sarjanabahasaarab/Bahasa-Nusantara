/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import { buatKonfigurasiGrubNusantara } from '../../src/runtime/os/boot/grub-branding';
let passed = 0;
function check(ok: boolean, message: string): void {
  if (!ok) throw new Error(message);
  passed++;
}
const config = buatKonfigurasiGrubNusantara();
check(config.includes('set timeout=3'), 'Menu boot harus memberi jeda tiga detik');
check(config.includes('insmod gfxterm'), 'Mode grafis GRUB harus diaktifkan');
check(config.includes('insmod jpeg'), 'Dukungan JPEG harus dimuat');
check(config.includes('/boot/branding/nusantara-os-icon.jpg'), 'Splash harus memakai ikon resmi');
check(config.includes('background_image --mode=center'), 'Ikon tidak boleh diregangkan');
check(config.includes('terminal_output gfxterm serial'), 'Output grafis dan serial harus aktif');
check(config.includes('terminal_output console serial'), 'Fallback konsol harus tersedia');
check(config.includes('multiboot2 /boot/kernel.elf'), 'Kernel Multiboot2 harus tetap menjadi target');
console.log(`LULUS: ${passed}/${passed} pemeriksaan splash GRUB.`);
