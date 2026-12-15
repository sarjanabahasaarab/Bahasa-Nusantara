/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 218 — Boot splash renderer contract tests.
 */
import assert from 'node:assert/strict';
import { LinearFramebufferSurface } from '../../src/runtime/os/drivers/linear-framebuffer-surface.js';
import { drawNusantaraBootSplash, drawNusantaraBootSplashFrame } from '../../src/runtime/os/drivers/nusantara-boot-splash.js';

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS] ' + name);
}

test('218.1 menggambar latar dan lambang pada RGB 32-bit', () => {
  const width = 320, height = 200, pitch = width * 4;
  const memory = new Uint8Array(pitch * height);
  const surface = new LinearFramebufferSurface(
    { width, height, pitch, bitsPerPixel: 32, channelOrder: 'RGB' }, memory,
  );
  assert.equal(drawNusantaraBootSplash(surface), true);
  assert.deepEqual([...memory.slice(0, 4)], [36, 52, 81, 255]);
  assert.ok(memory.some((value, index) => index % 4 === 0 && value === 214),
    'warna emas harus muncul pada lambang');
  assert.ok(memory.some((value, index) => index % 4 === 0 && value === 197),
    'pita merah harus muncul');
  assert.ok(memory.some((value, index) => index % 4 === 0 && value === 248),
    'pita putih harus muncul');
});

test('218.2 mendukung BGR 24-bit dan pitch dengan padding', () => {
  const width = 64, height = 48, pitch = width * 3 + 8;
  const memory = new Uint8Array(pitch * height);
  const surface = new LinearFramebufferSurface(
    { width, height, pitch, bitsPerPixel: 24, channelOrder: 'BGR' }, memory,
  );
  assert.equal(drawNusantaraBootSplash(surface), true);
  assert.ok(memory.some((value, index) => index % 3 === 2 && value === 197));
});

test('218.3 tidak menggambar pada resolusi terlalu kecil', () => {
  const memory = new Uint8Array(32 * 32 * 4);
  const surface = new LinearFramebufferSurface(
    { width: 32, height: 32, pitch: 128, bitsPerPixel: 32, channelOrder: 'RGB' }, memory,
  );
  assert.equal(drawNusantaraBootSplash(surface), false);
  assert.ok(memory.every(value => value === 0));
});

test('218.4 tidak menulis di luar rentang buffer', () => {
  const width = 80, height = 60, pitch = width * 4 + 16;
  const memory = new Uint8Array(pitch * height).fill(0xA5);
  const surface = new LinearFramebufferSurface(
    { width, height, pitch, bitsPerPixel: 32, channelOrder: 'RGB' }, memory,
  );
  assert.equal(drawNusantaraBootSplash(surface), true);
  for (let row = 0; row < height; row++) {
    assert.ok(memory.slice(row * pitch + width * 4, (row + 1) * pitch)
      .every(value => value === 0xA5), 'padding pitch tidak boleh berubah');
  }
});

test('218.5 animasi dua garis merah-putih bergerak deterministik dan membungkus', () => {
  const width = 320, height = 200, pitch = width * 4;
  const memory = new Uint8Array(pitch * height);
  const surface = new LinearFramebufferSurface(
    { width, height, pitch, bitsPerPixel: 32, channelOrder: 'RGB' }, memory,
  );
  assert.equal(drawNusantaraBootSplash(surface), true);
  const first = memory.slice();
  assert.equal(drawNusantaraBootSplashFrame(surface, 12), true);
  const second = memory.slice();
  assert.notDeepEqual(second, first, 'posisi garis harus berubah antarbingkai');
  assert.equal(drawNusantaraBootSplashFrame(surface, 320), true, 'frame counter boleh berputar pada lebar trek');
  assert.throws(() => drawNusantaraBootSplashFrame(surface, -1), /nonnegatif/);
  assert.throws(() => drawNusantaraBootSplashFrame(surface, 1.5), /nonnegatif/);
});

test('218.6 menolak objek permukaan yang tidak valid', () => {
  assert.throws(() => drawNusantaraBootSplash(null as unknown as LinearFramebufferSurface),
    /Permukaan framebuffer/);
});

console.log('HASIL PHASE 218:', passed, 'LULUS');
