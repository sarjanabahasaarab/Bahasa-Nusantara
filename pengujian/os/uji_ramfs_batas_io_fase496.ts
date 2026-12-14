/**
 * SPDX-License-Identifier: Apache-2.0
 * Fase 496 — validasi rentang I/O RamFS.
 */
import assert from 'node:assert/strict';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';

const fs = new RamFS();
assert.equal(fs.mount(), true);
assert.equal(fs.create('/dokumen.txt', 'regular'), true);
const awal = new TextEncoder().encode('NUSANTARA');
assert.equal(fs.write('/dokumen.txt', 0, awal), awal.byteLength);
const ukuranAwal = fs.stat('/dokumen.txt')!.size;

for (const offset of [-1, 0.5, Number.NaN, Number.POSITIVE_INFINITY, Number.NEGATIVE_INFINITY]) {
  assert.equal(fs.read('/dokumen.txt', offset, 1), null, `read menolak offset ${offset}`);
  assert.equal(fs.write('/dokumen.txt', offset, new Uint8Array([1])), -1,
    `write menolak offset ${offset}`);
}
for (const length of [-1, 0.5, Number.NaN, Number.POSITIVE_INFINITY]) {
  assert.equal(fs.read('/dokumen.txt', 0, length), null, `read menolak panjang ${length}`);
}
assert.equal(fs.read('/dokumen.txt', Number.MAX_SAFE_INTEGER, 2), null,
  'read menolak penjumlahan offset + panjang yang overflow');
assert.equal(fs.read('/dokumen.txt', 0, 0)?.byteLength, 0);
assert.equal(fs.write('/dokumen.txt', 0, new Uint8Array(0)), 0);
assert.equal(fs.stat('/dokumen.txt')!.size, ukuranAwal,
  'write kosong tidak mengubah ukuran berkas');

assert.equal(fs.write('/dokumen.txt', Number.MAX_SAFE_INTEGER - 1, new Uint8Array([7])), -1,
  'alokasi TypedArray yang tidak dapat dipenuhi harus gagal dengan kode, bukan exception');
assert.equal(fs.stat('/dokumen.txt')!.size, ukuranAwal,
  'kegagalan alokasi tidak boleh mengubah ukuran berkas');
assert.deepEqual([...fs.read('/dokumen.txt', 0, ukuranAwal)!], [...awal],
  'kegagalan I/O tidak boleh merusak isi berkas lama');
assert.equal(fs.write('/dokumen.txt', 3, new Uint8Array([65, 66])), 2);
assert.equal(new TextDecoder().decode(fs.read('/dokumen.txt', 0, 9)!), 'NUSABCDRA');
assert.equal(fs.read('/folder-tidak-ada', 0, 1), null);
assert.equal(fs.write('/folder-tidak-ada', 0, new Uint8Array([1])), -1);
console.log('[LULUS] Fase 496: validasi rentang I/O dan kegagalan alokasi RamFS.');
