/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 219 — Splash activation must require a live mapped framebuffer.
 */
import assert from 'node:assert/strict';
import { MappedFramebuffer, type PhysicalFramebufferMapper } from '../../src/runtime/os/drivers/mapped-framebuffer.js';
import { validasiModeFramebufferMultiboot2 } from '../../src/runtime/os/boot/multiboot2-framebuffer-mode.js';

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS]', name);
}

const width = 80, height = 60, pitch = width * 4;
const mode = validasiModeFramebufferMultiboot2({
  address: 0xE0000000n, pitch, width, height, bitsPerPixel: 32,
  framebufferType: 1, redPosition: 16, redMaskSize: 8,
  greenPosition: 8, greenMaskSize: 8, bluePosition: 0, blueMaskSize: 8,
});
const memory = new Uint8Array(pitch * height);
let mapCalls = 0, unmapCalls = 0;
const mapper: PhysicalFramebufferMapper = {
  mapPhysicalRange(_base, length) {
    mapCalls++;
    assert.ok(length >= BigInt(memory.byteLength));
    return memory;
  },
  unmapPhysicalRange() { unmapCalls++; },
};

test('219.1 splash tampil setelah HAL berhasil memetakan framebuffer', () => {
  const framebuffer = MappedFramebuffer.buka(mapper, mode);
  assert.equal(framebuffer.aktif, true);
  assert.equal(framebuffer.tampilkanSplashNusantara(), true);
  assert.ok(memory.some((value, index) => index % 4 === 0 && value === 214),
    'lambang emas harus benar-benar ditulis ke view framebuffer');
  assert.equal(mapCalls, 1);
});

test('219.2 descriptor tanpa objek mapping tidak dapat menggambar', () => {
  // The public activation API belongs to MappedFramebuffer, not the boot descriptor.
  assert.equal(typeof (mode as unknown as { tampilkanSplashNusantara?: unknown })
    .tampilkanSplashNusantara, 'undefined');
});

test('219.3 splash ditolak setelah framebuffer ditutup/unmap', () => {
  const framebuffer = MappedFramebuffer.buka(mapper, mode);
  framebuffer.tutup();
  assert.equal(framebuffer.aktif, false);
  memory.fill(0);
  assert.equal(framebuffer.tampilkanSplashNusantara(), false);
  assert.ok(memory.every(value => value === 0), 'buffer tidak boleh disentuh setelah unmap');
  assert.equal(unmapCalls, 1);
});

test('219.4 penutupan berulang tidak mengulang unmap', () => {
  const framebuffer = MappedFramebuffer.buka(mapper, mode);
  framebuffer.tutup();
  framebuffer.tutup();
  assert.equal(unmapCalls, 2);
});

console.log('HASIL PHASE 219:', passed, 'LULUS');
