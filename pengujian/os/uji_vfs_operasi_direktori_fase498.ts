/**
 * SPDX-License-Identifier: Apache-2.0
 * Fase 498 — operasi direktori VFS yang aman.
 */
import assert from 'node:assert/strict';
import { RamFS, VirtualFileSystem } from '../../src/runtime/os/index.js';

const fs = new RamFS();
const vfs = new VirtualFileSystem();
assert.equal(vfs.mount('/', fs), true);

// Pembuatan direktori hanya berhasil jika induknya sudah ada.
assert.equal(vfs.mkdir('/dokumen'), true);
assert.equal(vfs.stat('/dokumen')?.type, 'directory');
assert.equal(vfs.mkdir('/dokumen/sub'), true);
assert.equal(vfs.mkdir('/dokumen/sub'), false, 'nama yang sudah ada tidak boleh ditimpa');
assert.equal(vfs.mkdir('/tidak-ada/sub'), false, 'parent yang tidak ada harus ditolak');
assert.equal(vfs.mkdir('/izin-negatif', -1), false);
assert.equal(vfs.mkdir('/izin-pecahan', 0.5), false);
assert.equal(vfs.mkdir('/izin-terlalu-besar', 0o10000), false);

// rmdir harus membedakan direktori dari berkas dan hanya menghapus direktori kosong.
assert.equal(vfs.rmdir('/dokumen'), false, 'direktori non-kosong tidak boleh dihapus');
assert.equal(vfs.stat('/dokumen')?.type, 'directory');
assert.equal(vfs.mkdir('/kosong'), true);
assert.equal(vfs.rmdir('/kosong'), true);
assert.equal(vfs.stat('/kosong'), null);
assert.equal(vfs.rmdir('/kosong'), false, 'direktori yang sudah hilang tidak dapat dihapus ulang');
assert.equal(vfs.open('/dokumen/catatan.txt', 'w'), 3);
assert.equal(vfs.close(3), true);
assert.equal(vfs.rmdir('/dokumen/catatan.txt'), false, 'rmdir tidak boleh menghapus berkas reguler');
assert.equal(vfs.unlink('/dokumen/catatan.txt'), true);
assert.equal(vfs.rmdir('/dokumen/sub'), true);
assert.equal(vfs.rmdir('/dokumen'), true);

// Root mount tidak boleh dihapus.
assert.equal(vfs.rmdir('/'), false);
assert.equal(vfs.stat('/')?.type, 'directory');

// Input runtime yang tidak aman ditolak di batas VFS sebelum normalisasi.
for (const path of ['', '/bad\u0000name', '/bad\u001fname', '/' + 'x'.repeat(256),
  '/' + 'x'.repeat(4097)]) {
  assert.equal(vfs.resolve(path), null);
  assert.equal(vfs.mkdir(path), false);
  assert.equal(vfs.rmdir(path), false);
}
assert.equal(vfs.resolve(null as unknown as string), null);
assert.equal(vfs.resolve(42 as unknown as string), null);
console.log('[LULUS] Fase 498: mkdir/rmdir, batas izin, root protection, dan validasi jalur VFS.');
