/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji enforcement capability pada operasi VFS berbasis PID scheduler aktif.
 */
import assert from 'node:assert/strict';
import { berikanKapabilitasProsesNAS } from '../../src/paket/nas-process-capabilities.js';
import {
  CapabilityAwareVfs, ProcessManager, KernelScheduler, RamFS, VirtualFileSystem,
  buatPenyediaPidAktifDariScheduler,
} from '../../src/runtime/os/index.js';

const scheduler = new KernelScheduler();
const manager = new ProcessManager(buatPenyediaPidAktifDariScheduler(scheduler));
const kernel = manager.process_lookup(0)!;
const app = manager.process_create('vfs-terbatas');
assert.equal(manager.process_start(app.pid), true);
const appThread = app.getAllThreads()[0];
// Aplikasi mendapat prioritas lebih tinggi untuk memasuki konteks user.
// Prioritas diturunkan sementara saat pengujian membutuhkan otoritas kernel.
appThread.priority = 2;
scheduler.addThread(kernel.getAllThreads()[0]);
// Pastikan konteks kernel aktif sebelum thread aplikasi masuk antrean.
assert.equal(scheduler.schedule()?.pid, 0);
scheduler.addThread(app.getAllThreads()[0]);

const vfs = new VirtualFileSystem(), ramfs = new RamFS();
assert.equal(vfs.mount('/', ramfs), true);
assert.equal(vfs.mkdir('/ruang'), true);
assert.equal(vfs.open('/ruang/rahasia.txt', 'w'), 3);
assert.equal(vfs.write(3, new TextEncoder().encode('isi-rahasia')), 11);
assert.equal(vfs.close(3), true);
const secure = new CapabilityAwareVfs(vfs, manager);

appThread.priority = 2;
assert.equal(scheduler.schedule()?.pid, app.pid);
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1);
assert.equal(secure.mkdir('/ruang/sub'), false);
assert.equal(secure.open('/ruang/../rahasia.txt', 'r'), -1);

appThread.priority = 1;
assert.equal(scheduler.schedule()?.pid, 0);
const izinNASDitolak = berikanKapabilitasProsesNAS(
  manager, app.pid, ['berkas-baca', 'jaringan'], '/ruang',
);
assert.equal(izinNASDitolak.sukses, false, 'izin jaringan yang belum didukung harus ditolak');
assert.equal(manager.has_capability(app.pid, 'filesystem.read', '/ruang/rahasia.txt'), false,
  'permintaan campuran tidak boleh memberi hak parsial');

const izinNAS = berikanKapabilitasProsesNAS(
  manager, app.pid, ['berkas-baca', 'berkas-tulis'], '/ruang',
);
assert.equal(izinNAS.sukses, true, 'izin manifest NAS harus dipetakan ke kapabilitas VFS');
assert.deepEqual([...izinNAS.kapabilitasDiberikan].sort(),
  ['filesystem.create', 'filesystem.read', 'filesystem.traverse', 'filesystem.write'].sort());
assert.equal(manager.has_capability(app.pid, 'filesystem.read', '/ruang/rahasia.txt'), true);
assert.equal(manager.has_capability(app.pid, 'filesystem.read', '/ruang-lain/rahasia.txt'), false,
  'cakupan manifest NAS tidak boleh meluas ke direktori lain');
appThread.priority = 2;
assert.equal(scheduler.schedule()?.pid, app.pid);

const fd = secure.open('/ruang/rahasia.txt', 'r');
assert.ok(fd >= 3, 'descriptor VFS harus valid dan tidak harus digunakan ulang setelah close');
assert.equal(new TextDecoder().decode(secure.read(fd, 32)!), 'isi-rahasia');
assert.equal(secure.write(fd, new TextEncoder().encode('ubah')), -1);
assert.equal(secure.close(fd), true);

appThread.priority = 1;
assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.revoke_capability(app.pid, 'filesystem.read', '/ruang'), true);
assert.equal(scheduler.schedule()?.pid, app.pid);
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1);
const writeFd = secure.open('/ruang/rahasia.txt', 'w');
assert.ok(writeFd >= 3, 'descriptor tulis harus valid dan monotonik');
assert.equal(secure.write(writeFd, new TextEncoder().encode('baru')), 4);
assert.equal(secure.read(writeFd, 4), null);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.process_terminate(app.pid), true);
assert.equal(manager.has_capability(app.pid, 'filesystem.read', '/ruang/rahasia.txt'), false,
  'seluruh kapabilitas harus dicabut otomatis saat proses diterminasi');
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1,
  'proses yang sudah berakhir tidak boleh membuka berkas melalui VFS');
assert.equal(secure.mkdir('/ruang/setelah-terminasi'), false,
  'proses yang sudah berakhir tidak boleh membuat direktori melalui VFS');
assert.equal(vfs.getOpenHandlesCount(app.pid), 0, 'descriptor ditutup otomatis saat proses diterminasi');
console.log('[LULUS] Uji VFS capability-aware, pencabutan izin, dan fail-closed selesai.');
