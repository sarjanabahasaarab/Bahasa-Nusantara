/**
 * SPDX-License-Identifier: Apache-2.0
 * Fase 497 — validasi nama dan jalur RamFS.
 */
import assert from 'node:assert/strict';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';

const fs = new RamFS();
assert.equal(fs.mount(), true);
assert.equal(fs.create('/dokumen.txt', 'regular'), true);
assert.equal(fs.write('/dokumen.txt', 0, new TextEncoder().encode('AMAN')), 4);

const invalidPaths = [
  '', '/nama\u0000rahasia', '/nama\u0001rahasia', '/nama\u001frahasia',
  '/nama\u007frahasia', '/'.concat('a'.repeat(256)),
  '/'.concat('é'.repeat(128)),
  '/'.concat(('a/'.repeat(2048))),
];
for (const path of invalidPaths) {
  assert.equal(fs.lookup(path), null, 'lookup menolak jalur tidak valid');
  assert.equal(fs.stat(path), null, 'stat menolak jalur tidak valid');
  assert.equal(fs.create(path, 'regular'), false, 'create menolak jalur tidak valid');
  assert.equal(fs.read(path, 0, 1), null, 'read menolak jalur tidak valid');
  assert.equal(fs.write(path, 0, new Uint8Array([1])), -1, 'write menolak jalur tidak valid');
  assert.equal(fs.truncate(path), false, 'truncate menolak jalur tidak valid');
  assert.equal(fs.remove(path), false, 'remove menolak jalur tidak valid');
  assert.equal(fs.readdir(path), null, 'readdir menolak jalur tidak valid');
}
assert.equal(fs.rename('/dokumen.txt', '/nama\u0000baru.txt'), false,
  'rename menolak nama tujuan dengan NUL');
assert.equal(fs.rename('/nama\u0000lama.txt', '/tujuan.txt'), false,
  'rename menolak nama sumber dengan NUL');
assert.equal(fs.stat('/dokumen.txt')?.size, 4);
assert.equal(new TextDecoder().decode(fs.read('/dokumen.txt', 0, 4)!), 'AMAN',
  'penolakan jalur tidak valid tidak boleh mengubah berkas yang sah');

// Batas maksimum komponen dihitung dalam byte UTF-8, bukan jumlah karakter.
const nama255 = 'é'.repeat(127) + 'a';
assert.equal(new TextEncoder().encode(nama255).byteLength, 255);
assert.equal(fs.create('/' + nama255, 'regular'), true);
assert.equal(fs.create('/' + 'a'.repeat(256), 'regular'), false);
console.log('[LULUS] Fase 497: validasi panjang jalur, komponen UTF-8, dan control character.');
