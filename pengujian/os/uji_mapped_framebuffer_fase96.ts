/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 96 — HAL framebuffer mapping contract.
 */
import assert from 'node:assert/strict';
import { MappedFramebuffer, type PhysicalFramebufferMapper } from '../../src/runtime/os/drivers/mapped-framebuffer.js';
import { validasiModeFramebufferMultiboot2 } from '../../src/runtime/os/boot/multiboot2-framebuffer-mode.js';

const tag = {
  address: 0xE0000123n, pitch: 64, width: 16, height: 4,
  bitsPerPixel: 32, framebufferType: 1,
  redPosition: 16, redMaskSize: 8, greenPosition: 8, greenMaskSize: 8,
  bluePosition: 0, blueMaskSize: 8,
};
const mode = validasiModeFramebufferMultiboot2(tag);
let mapped: { base: bigint; length: bigint; policy: string } | undefined;
let unmapped: { base: bigint; length: bigint } | undefined;
const memory = new Uint8Array(4096);
const mapper: PhysicalFramebufferMapper = {
  mapPhysicalRange(base, length, policy) {
    mapped = { base, length, policy };
    return memory;
  },
  unmapPhysicalRange(base, length) { unmapped = { base, length }; },
};
let passed = 0;
function test(name: string, run: () => void) { run(); passed++; console.log('[LULUS]', name); }

test('96.1 menyelaraskan alamat fisik ke batas halaman dan mempertahankan offset', () => {
  const fb = MappedFramebuffer.buka(mapper, mode);
  assert.equal(mapped?.base, 0xE0000000n);
  assert.equal(mapped?.length, 4096n);
  assert.equal(mapped?.policy, 'write-combining');
  assert.equal(fb.physicalAddress, 0xE0000123n);
  assert.equal(fb.byteOffset, 0x123);
  assert.equal(fb.surface.config.width, 16);
  fb.tutup();
});
test('96.2 tutup melepas tepat rentang yang dipetakan dan idempoten', () => {
  const fb = MappedFramebuffer.buka(mapper, mode, { cachePolicy: 'uncached' });
  fb.tutup();
  const first = unmapped;
  fb.tutup();
  assert.deepEqual(unmapped, first);
  assert.equal(fb.aktif, false);
});
test('96.3 menolak ukuran halaman bukan pangkat dua', () => {
  assert.throws(() => MappedFramebuffer.buka(mapper, mode, { pageSize: 3000n }), /pangkat dua/);
});
test('96.4 menolak view HAL yang terlalu kecil dan meminta unmap', () => {
  const shortMapper: PhysicalFramebufferMapper = {
    mapPhysicalRange: () => new Uint8Array(8),
    unmapPhysicalRange: (base, length) => { unmapped = { base, length }; },
  };
  assert.throws(() => MappedFramebuffer.buka(shortMapper, mode), /lebih kecil/);
  assert.ok(unmapped);
});
test('96.5 menolak deskriptor kosong sebelum meminta pemetaan', () => {
  let calls = 0;
  const spy: PhysicalFramebufferMapper = {
    mapPhysicalRange: () => { calls++; return memory; },
    unmapPhysicalRange: () => {},
  };
  assert.throws(() => MappedFramebuffer.buka(spy, { ...mode, byteLength: 0n }), /tidak sah/);
  assert.equal(calls, 0);
});
test('96.6 menolak rentang yang melampaui ruang alamat uint64', () => {
  assert.throws(() => MappedFramebuffer.buka(mapper, {
    ...mode, physicalAddress: (1n << 64n) - 100n, byteLength: 4096n,
  }), /overflow/);
});
console.log('HASIL PHASE 96:', passed, 'LULUS');
