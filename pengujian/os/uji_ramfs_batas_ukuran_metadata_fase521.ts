/**
 * SPDX-License-Identifier: Apache-2.0
 * Phase 521 — batas ukuran berkas dan metadata RamFS.
 */
import assert from 'node:assert/strict';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';

const fs = new RamFS('/', 16);
assert.equal(fs.mount(), true);

// Batas konfigurasi harus eksplisit dan tidak boleh membuka jalan ke alokasi
// tak terbatas atau ukuran pecahan/tidak aman.
for (const limit of [0, -1, 1.5, Number.NaN, Number.POSITIVE_INFINITY, 1024 ** 3 + 1]) {
  assert.throws(() => new RamFS('/', limit), RangeError);
}

assert.equal(fs.create('/data.bin', 'regular', 0o640), true);
assert.equal(fs.create('/mode-negatif', 'regular', -1), false);
assert.equal(fs.create('/mode-pecahan', 'regular', 0o644 + 0.5), false);
assert.equal(fs.create('/mode-nan', 'regular', Number.NaN), false);
assert.equal(fs.create('/mode-terlalu-besar', 'regular', 0o10000), false);
assert.equal(fs.create('/tipe-tidak-valid', 'socket' as never), false);
assert.equal(fs.stat('/data.bin')?.permissions, 0o640);

const initial = new TextEncoder().encode('AMAN');
assert.equal(fs.write('/data.bin', 0, initial), initial.length);

// Ukuran sparse juga dibatasi sebelum TypedArray dialokasikan.
assert.equal(fs.write('/data.bin', 16, new Uint8Array([1])), -1);
assert.equal(fs.write('/data.bin', 15, new Uint8Array([1, 2])), -1);
assert.equal(fs.stat('/data.bin')?.size, 4);
assert.equal(new TextDecoder().decode(fs.read('/data.bin', 0, 8)!), 'AMAN');

// Tepat pada batas masih sah.
assert.equal(fs.write('/data.bin', 12, new Uint8Array([1, 2, 3, 4])), 4);
assert.equal(fs.stat('/data.bin')?.size, 16);
assert.equal(fs.write('/data.bin', 16, new Uint8Array([5])), -1);

console.log('[LULUS] Phase 521: batas ukuran file, alokasi sparse, dan metadata RamFS.');
