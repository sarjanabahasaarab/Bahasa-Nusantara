/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 523: descriptor harus terikat pada generasi proses yang membukanya.
 */
import assert from 'node:assert/strict';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';
import { CapabilityAwareVfs } from '../../src/runtime/os/security/capability-aware-vfs.js';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';
import { VirtualFileSystem } from '../../src/runtime/os/filesystem/vfs.js';

let currentPid = 0;
const manager = new ProcessManager(() => currentPid);
const app = manager.process_create('descriptor-generation-test');
assert.equal(manager.process_start(app.pid), true);
const generation = manager.get_process_generation(app.pid);
assert.ok(generation);
assert.equal(manager.is_process_generation_active(app.pid, generation), true);

const vfs = new VirtualFileSystem();
const fs = new RamFS();
assert.equal(vfs.mount('/', fs), true);
assert.equal(vfs.open('/private.txt', 'w'), 3);
assert.equal(vfs.write(3, new TextEncoder().encode('private')), 7);
assert.equal(vfs.close(3), true);
const secure = new CapabilityAwareVfs(vfs, manager);
assert.equal(manager.grant_capability(app.pid, 'filesystem.traverse', '/'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.read', '/private.txt'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.write', '/private.txt'), true);
currentPid = app.pid;
const fd = secure.open('/private.txt', 'r');
assert.ok(fd >= 3);
assert.equal(new TextDecoder().decode(secure.read(fd, 16)!), 'private');
assert.equal(secure.read(fd, -1), null, 'panjang baca negatif ditolak');
assert.equal(secure.read(fd, 1024 * 1024 + 1), null, 'baca di atas 1 MiB ditolak');
const writeFd = secure.open('/private.txt', 'rw');
assert.ok(writeFd >= 3);
assert.equal(secure.write(writeFd, new Uint8Array(1024 * 1024 + 1)), -1, 'tulis di atas 1 MiB ditolak');
assert.equal(secure.write(writeFd, 'bukan-byte' as unknown as Uint8Array), -1, 'data non-Uint8Array ditolak');
assert.equal(secure.close(writeFd), true);
assert.equal(secure.seek(fd, Number.MAX_SAFE_INTEGER + 1, 'set'), -1, 'offset tidak aman ditolak');
assert.equal(secure.seek(fd, 0, 'invalid' as 'set'), -1, 'mode seek tidak dikenal ditolak');
assert.equal(secure.open('/' + 'a'.repeat(4096), 'r'), -1, 'jalur di atas 4096 byte ditolak');
assert.equal(secure.open('/' + 'a'.repeat(256), 'r'), -1, 'segmen jalur di atas 255 byte ditolak');
assert.equal(secure.open('/' + 'é'.repeat(128), 'r'), -1, 'batas segmen dihitung dalam byte UTF-8, bukan jumlah karakter');
for (const invalidPath of [
  'private.txt',
  '/private.txt/../private.txt',
  '/private\\private.txt',
  '/private\u0001.txt',
  '/private\u007f.txt',
  '/private\u0000.txt',
]) {
  assert.equal(secure.open(invalidPath, 'r'), -1, `jalur berbahaya ditolak: ${JSON.stringify(invalidPath)}`);
}
const normalizedFd = secure.open('/./private.txt', 'r');
assert.ok(normalizedFd >= 3, 'segmen titik dinormalisasi secara konsisten');
assert.equal(secure.close(normalizedFd), true);
assert.equal(vfs.getOpenHandlesCount(app.pid), 1, 'penolakan jalur tidak boleh membuat descriptor bocor');


currentPid = 0;
manager.process_exit(app.pid, 0);
assert.equal(manager.is_process_generation_active(app.pid, generation), false);
currentPid = app.pid;
assert.equal(secure.read(fd, 16), null, 'descriptor generasi lama tidak boleh dipakai setelah proses exit');
assert.equal(secure.seek(fd, 0, 'set'), -1, 'seek descriptor generasi lama harus ditolak');
assert.equal(secure.close(fd), false, 'descriptor yang sudah dicabut tidak boleh ditutup dari konteks lain');
assert.equal(vfs.getOpenHandlesCount(app.pid), 0, 'seluruh handle harus dibersihkan saat proses exit');
secure.dispose();
console.log('[LULUS] Fase 528: batas input dan kanonisasi jalur VFS dan ikatan generasi descriptor diverifikasi.');
