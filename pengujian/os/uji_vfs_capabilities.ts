/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji enforcement capability pada operasi VFS berbasis PID scheduler aktif.
 */
import assert from 'node:assert/strict';
import {
  CapabilityAwareVfs, ProcessManager, KernelScheduler, RamFS, VirtualFileSystem,
  buatPenyediaPidAktifDariScheduler,
} from '../../src/runtime/os/index.js';

const scheduler = new KernelScheduler();
const manager = new ProcessManager(buatPenyediaPidAktifDariScheduler(scheduler));
const kernel = manager.process_lookup(0)!;
const app = manager.process_create('vfs-terbatas');
assert.equal(manager.process_start(app.pid), true);
scheduler.addThread(kernel.getAllThreads()[0]);
scheduler.addThread(app.getAllThreads()[0]);

const vfs = new VirtualFileSystem(), ramfs = new RamFS();
assert.equal(vfs.mount('/', ramfs), true);
assert.equal(vfs.mkdir('/ruang'), true);
assert.equal(vfs.open('/ruang/rahasia.txt', 'w'), 3);
assert.equal(vfs.write(3, new TextEncoder().encode('isi-rahasia')), 11);
assert.equal(vfs.close(3), true);
const secure = new CapabilityAwareVfs(vfs, manager);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(scheduler.schedule()?.pid, app.pid);
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1);
assert.equal(secure.mkdir('/ruang/sub'), false);
assert.equal(secure.open('/ruang/../rahasia.txt', 'r'), -1);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.grant_capability(app.pid, 'filesystem.traverse', '/ruang'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.read', '/ruang'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.write', '/ruang'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.create', '/ruang'), true);
assert.equal(scheduler.schedule()?.pid, app.pid);

const fd = secure.open('/ruang/rahasia.txt', 'r');
assert.equal(fd, 3);
assert.equal(new TextDecoder().decode(secure.read(fd, 32)!), 'isi-rahasia');
assert.equal(secure.write(fd, new TextEncoder().encode('ubah')), -1);
assert.equal(secure.close(fd), true);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.revoke_capability(app.pid, 'filesystem.read', '/ruang'), true);
assert.equal(scheduler.schedule()?.pid, app.pid);
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1);
const writeFd = secure.open('/ruang/rahasia.txt', 'w');
assert.equal(writeFd, 3);
assert.equal(secure.write(writeFd, new TextEncoder().encode('baru')), 4);
assert.equal(secure.read(writeFd, 4), null);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.process_terminate(app.pid), true);
assert.equal(vfs.getOpenHandlesCount(app.pid), 0, 'descriptor ditutup otomatis saat proses diterminasi');
console.log('[LULUS] Uji VFS capability-aware dan fail-closed selesai.');
