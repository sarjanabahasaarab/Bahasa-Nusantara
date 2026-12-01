/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 94 — Linear framebuffer surface tests.
 */
import assert from 'node:assert/strict';
import { LinearFramebufferSurface } from '../../src/runtime/os/drivers/linear-framebuffer-surface.js';

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS] ' + name);
}
const red = { red: 255, green: 0, blue: 0 };

test('94.1 menulis piksel RGB 24-bit sesuai pitch', () => {
  const memory = new Uint8Array(24);
  const surface = new LinearFramebufferSurface({ width: 2, height: 2, pitch: 12, bitsPerPixel: 24, channelOrder: 'RGB' }, memory);
  assert.equal(surface.putPixel(1, 1, red), true);
  assert.deepEqual([...memory.slice(15, 18)], [255, 0, 0]);
});
test('94.2 menulis kanal BGR dengan urutan yang benar', () => {
  const memory = new Uint8Array(4);
  const surface = new LinearFramebufferSurface({ width: 1, height: 1, pitch: 4, bitsPerPixel: 32, channelOrder: 'BGR' }, memory);
  surface.putPixel(0, 0, { red: 1, green: 2, blue: 3, alpha: 4 });
  assert.deepEqual([...memory], [3, 2, 1, 4]);
});
test('94.3 mengisi persegi dan memotong area di luar layar', () => {
  const memory = new Uint8Array(4 * 3 * 2);
  const surface = new LinearFramebufferSurface({ width: 3, height: 2, pitch: 12, bitsPerPixel: 32, channelOrder: 'RGB' }, memory);
  assert.equal(surface.fillRect(-1, 0, 3, 2, red), 4);
  assert.deepEqual([...memory.slice(0, 12)], [255,0,0,255, 255,0,0,255, 0,0,0,0]);
});
test('94.4 clear mengisi seluruh piksel tanpa merusak padding pitch', () => {
  const memory = new Uint8Array(16).fill(9);
  const surface = new LinearFramebufferSurface({ width: 1, height: 2, pitch: 8, bitsPerPixel: 32, channelOrder: 'RGB' }, memory);
  surface.clear({ red: 0, green: 0, blue: 0 });
  assert.deepEqual([...memory], [0,0,0,255,9,9,9,9,0,0,0,255,9,9,9,9]);
});
test('94.5 menolak pitch dan kapasitas buffer yang tidak cukup', () => {
  assert.throws(() => new LinearFramebufferSurface({ width: 2, height: 1, pitch: 5, bitsPerPixel: 24, channelOrder: 'RGB' }, new Uint8Array(5)), /Pitch/);
  assert.throws(() => new LinearFramebufferSurface({ width: 2, height: 2, pitch: 8, bitsPerPixel: 32, channelOrder: 'RGB' }, new Uint8Array(8)), /Pitch/);
});
test('94.6 menolak warna di luar rentang byte dan koordinat pecahan', () => {
  const surface = new LinearFramebufferSurface({ width: 1, height: 1, pitch: 4, bitsPerPixel: 32, channelOrder: 'RGB' }, new Uint8Array(4));
  assert.throws(() => surface.putPixel(0, 0, { red: 256, green: 0, blue: 0 }), /0–255/);
  assert.equal(surface.putPixel(0.5, 0, red), false);
});
test('94.7 memotong persegi yang seluruhnya di luar layar', () => {
  const surface = new LinearFramebufferSurface({ width: 2, height: 2, pitch: 8, bitsPerPixel: 32, channelOrder: 'RGB' }, new Uint8Array(16));
  assert.equal(surface.fillRect(4, 4, 2, 2, red), 0);
});
console.log('HASIL PHASE 94:', passed, 'LULUS');
