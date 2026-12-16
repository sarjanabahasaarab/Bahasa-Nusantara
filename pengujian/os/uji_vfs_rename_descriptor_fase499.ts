/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 499: descriptor terbuka tetap valid setelah rename/move.
 */
import assert from 'node:assert/strict';
import { RamFS, VirtualFileSystem } from '../../src/runtime/os/index.js';

const vfs = new VirtualFileSystem();
const ramfs = new RamFS();
assert.equal(vfs.mount('/', ramfs), true);

assert.equal(vfs.mkdir('/dokumen'), true);
const fileFd = vfs.open('/dokumen/catatan.txt', 'rw');
assert.ok(fileFd >= 3);
assert.equal(vfs.write(fileFd, new TextEncoder().encode('NUSANTARA')), 9);
assert.equal(vfs.seek(fileFd, 0, 'set'), 0);
assert.equal(vfs.rename('/dokumen/catatan.txt', '/dokumen/arsip.txt'), true);
assert.equal(new TextDecoder().decode(vfs.read(fileFd, 32)!), 'NUSANTARA',
  'descriptor file harus tetap dapat membaca inode setelah rename');
assert.equal(vfs.close(fileFd), true);
assert.equal(vfs.stat('/dokumen/catatan.txt'), null);
assert.equal(vfs.stat('/dokumen/arsip.txt')?.size, 9);

assert.equal(vfs.mkdir('/asal'), true);
assert.equal(vfs.mkdir('/asal/sub'), true);
const nestedFd = vfs.open('/asal/sub/data.bin', 'rw');
assert.ok(nestedFd >= 3);
assert.equal(vfs.write(nestedFd, new TextEncoder().encode('tetap-terbuka')), 13);
assert.equal(vfs.seek(nestedFd, 0, 'set'), 0);
assert.equal(vfs.rename('/asal', '/tujuan'), true);
assert.equal(new TextDecoder().decode(vfs.read(nestedFd, 32)!), 'tetap-terbuka',
  'descriptor di dalam direktori harus mengikuti jalur direktori yang dipindahkan');
assert.equal(vfs.close(nestedFd), true);
assert.equal(vfs.stat('/tujuan/sub/data.bin')?.size, 13);
assert.equal(vfs.stat('/asal'), null);

// Operasi gagal tidak boleh mengubah descriptor atau pohon direktori.
const stableFd = vfs.open('/tujuan/sub/data.bin', 'r');
assert.ok(stableFd >= 3);
assert.equal(vfs.rename('/tujuan/sub/data.bin', '/tujuan/sub/data.bin'), false);
assert.equal(vfs.rename('/tujuan/sub/data.bin', '/hilang/data.bin'), false);
assert.equal(new TextDecoder().decode(vfs.read(stableFd, 32)!), 'tetap-terbuka');
assert.equal(vfs.close(stableFd), true);

assert.equal(vfs.mkdir('/tujuan/sub/anak'), true);
assert.equal(vfs.rename('/tujuan', '/tujuan/sub/anak/tujuan'), false,
  'filesystem harus menolak pemindahan direktori ke dalam turunannya');
console.log('[LULUS] Fase 499: descriptor tetap valid setelah rename dan move.');
