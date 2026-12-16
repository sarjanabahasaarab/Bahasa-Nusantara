/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 95 — Multiboot2 framebuffer mode validation.
 */
import assert from 'node:assert/strict';
import { validasiModeFramebufferMultiboot2, type Multiboot2RgbFramebufferTag } from '../../src/runtime/os/boot/multiboot2-framebuffer-mode.js';

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS] ' + name);
}
const base: Multiboot2RgbFramebufferTag = {
  address: 0xE0000000n, pitch: 1920 * 4, width: 1920, height: 1080,
  bitsPerPixel: 32, framebufferType: 1,
  redPosition: 16, redMaskSize: 8, greenPosition: 8, greenMaskSize: 8,
  bluePosition: 0, blueMaskSize: 8,
};

test('95.1 menerima mode RGB 32-bit dan menghitung rentang fisik', () => {
  const mode = validasiModeFramebufferMultiboot2(base);
  assert.equal(mode.physicalAddress, 0xE0000000n);
  assert.equal(mode.byteLength, BigInt(1920 * 4 * 1080));
  assert.equal(mode.config.channelOrder, 'BGR');
});
test('95.2 menerima RGB 24-bit dengan urutan kanal RGB', () => {
  const mode = validasiModeFramebufferMultiboot2({
    ...base, pitch: 1920 * 3, bitsPerPixel: 24,
    redPosition: 0, greenPosition: 8, bluePosition: 16,
  });
  assert.equal(mode.config.channelOrder, 'RGB');
});
test('95.3 menolak tipe indexed/EGA dan kedalaman tidak didukung', () => {
  assert.throws(() => validasiModeFramebufferMultiboot2({ ...base, framebufferType: 0 }), /tipe RGB/);
  assert.throws(() => validasiModeFramebufferMultiboot2({ ...base, bitsPerPixel: 16 }), /24 atau 32/);
});
test('95.4 menolak pitch yang lebih kecil dari baris piksel', () => {
  assert.throws(() => validasiModeFramebufferMultiboot2({ ...base, pitch: 100 }), /Pitch/);
});
test('95.5 menolak kanal RGB yang tidak 8-bit atau saling tumpang tindih', () => {
  assert.throws(() => validasiModeFramebufferMultiboot2({ ...base, redMaskSize: 5 }), /kanal RGB/i);
  assert.throws(() => validasiModeFramebufferMultiboot2({ ...base, bluePosition: 8 }), /tumpang tindih/);
});
test('95.6 menolak rentang framebuffer yang overflow uint64', () => {
  assert.throws(() => validasiModeFramebufferMultiboot2({
    ...base, address: (1n << 64n) - 10n, pitch: 40, width: 10, height: 2,
  }), /uint64/);
});
console.log('HASIL PHASE 95:', passed, 'LULUS');
