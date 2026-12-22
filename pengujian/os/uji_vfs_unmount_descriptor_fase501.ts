/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 501: unmount aman terhadap descriptor terbuka.
 */
import assert from 'node:assert/strict';
import { RamFS, VirtualFileSystem } from '../../src/runtime/os/index.js';

const vfs = new VirtualFileSystem();
const fs = new RamFS();
assert.equal(vfs.mount('/', fs), true);
assert.equal(vfs.mkdir('/data'), true);
const fd = vfs.openForProcess(71, '/data/penting.txt', 'rw');
assert.ok(fd >= 3);
assert.equal(vfs.writeForProcess(71, fd, new TextEncoder().encode('NUSANTARA')), 9);

// Penulisan memajukan offset descriptor ke akhir berkas; atur ulang offset
// sebelum membaca agar pengujian benar-benar memverifikasi isi yang ditulis.
assert.equal(vfs.seekForProcess(71, fd, 0, 'set'), 0);
assert.equal(vfs.getOpenHandlesCount(71), 1);

// Descriptor aktif dari proses mana pun mencegah pelepasan filesystem.
assert.equal(vfs.unmount('/'), false);
assert.equal(fs.isMounted(), true);
assert.equal(new TextDecoder().decode(vfs.readForProcess(71, fd, 32)!), 'NUSANTARA');

// Akhiri proses: semua descriptor dibersihkan dan unmount dapat dilakukan.
assert.equal(vfs.closeAllForProcess(71), 1);
assert.equal(vfs.getOpenHandlesCount(), 0);
assert.equal(vfs.unmount('/'), true);
assert.equal(fs.isMounted(), false);
assert.equal(vfs.resolve('/data/penting.txt'), null);
assert.equal(vfs.unmount('/'), false);

// Satu instance filesystem yang dipasang pada dua prefix tidak boleh
// dilepas ketika hanya salah satu mount yang dihapus.
const sharedVfs = new VirtualFileSystem();
const sharedFs = new RamFS();
assert.equal(sharedVfs.mount('/', sharedFs), true);
assert.equal(sharedVfs.mount('/cadangan', sharedFs), true);
assert.equal(sharedVfs.unmount('/cadangan'), true);
assert.equal(sharedFs.isMounted(), true);
assert.ok(sharedVfs.resolve('/data')?.fs === sharedFs);
assert.ok(sharedVfs.resolve('/cadangan')?.fs === sharedFs);
assert.equal(sharedVfs.unmount('/'), true);
assert.equal(sharedFs.isMounted(), false);
console.log('[LULUS] Fase 501: unmount melindungi descriptor aktif dan mount bersama.');
