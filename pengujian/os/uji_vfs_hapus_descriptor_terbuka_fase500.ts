/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 500: lindungi descriptor aktif dari penghapusan entri VFS.
 */
import assert from 'node:assert/strict';
import { RamFS, VirtualFileSystem } from '../../src/runtime/os/index.js';

const vfs = new VirtualFileSystem();
assert.equal(vfs.mount('/', new RamFS()), true);
assert.equal(vfs.mkdir('/dokumen'), true);

const writer = vfs.openForProcess(41, '/dokumen/catatan.txt', 'rw');
assert.ok(writer >= 3);
assert.equal(vfs.writeForProcess(41, writer, new TextEncoder().encode('data-awal')), 9);
assert.equal(vfs.seekForProcess(41, writer, 0, 'set'), 0);

// Descriptor milik proses lain juga harus melindungi berkas yang sama.
const reader = vfs.openForProcess(42, '/dokumen/catatan.txt', 'r');
assert.ok(reader >= 3);
assert.equal(vfs.unlink('/dokumen/catatan.txt'), false,
  'berkas dengan descriptor aktif tidak boleh dihapus');
assert.equal(vfs.unlink('/dokumen'), false,
  'unlink tidak boleh menghapus direktori');
assert.equal(vfs.rmdir('/dokumen'), false,
  'direktori yang masih berisi berkas tidak boleh dihapus');
assert.equal(new TextDecoder().decode(vfs.readForProcess(42, reader, 32)!), 'data-awal');

// Menutup satu descriptor belum cukup selama descriptor lain masih terbuka.
assert.equal(vfs.closeForProcess(41, writer), true);
assert.equal(vfs.unlink('/dokumen/catatan.txt'), false);
assert.equal(vfs.closeForProcess(42, reader), true);

// Setelah semua descriptor ditutup, unlink berhasil dan entri hilang.
assert.equal(vfs.unlink('/dokumen/catatan.txt'), true);
assert.equal(vfs.stat('/dokumen/catatan.txt'), null);
assert.equal(vfs.unlink('/dokumen/catatan.txt'), false);

// unlink tidak boleh menghapus direktori kosong; gunakan rmdir.
assert.equal(vfs.unlink('/dokumen'), false);
assert.equal(vfs.rmdir('/dokumen'), true);
assert.equal(vfs.stat('/dokumen'), null);
assert.equal(vfs.rmdir('/'), false);
console.log('[LULUS] Fase 500: penghapusan aman terhadap descriptor aktif.');
