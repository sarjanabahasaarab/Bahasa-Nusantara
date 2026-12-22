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
assert.equal(secure.open('/ruang/rahasia.txt', 'rw'), -1,
  'mode rw harus ditolak bila proses hanya memiliki hak tulis');
assert.equal(secure.open('/ruang/rahasia.txt', 'a'), -1,
  'mode append harus ditolak bila API juga mengizinkan pembacaan tanpa hak baca');
assert.equal(secure.open('/ruang/rahasia.txt', 'invalid' as never), -1,
  'mode yang tidak dikenal harus ditolak sebelum membuka descriptor');
const writeFd = secure.open('/ruang/rahasia.txt', 'w');
assert.ok(writeFd >= 3, 'descriptor tulis harus valid dan monotonik');
assert.equal(vfs.stat('/ruang/rahasia.txt')?.size, 0,
  'mode w harus memotong berkas lama saat dibuka');
assert.equal(secure.write(writeFd, new TextEncoder().encode('baru')), 4);
assert.equal(secure.read(writeFd, 4), null);
assert.equal(secure.close(writeFd), true);

// Setelah hak baca diberikan kembali oleh kernel, mode readable dapat dibuka.
assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.grant_capability(app.pid, 'filesystem.read', '/ruang'), true);
assert.equal(scheduler.schedule()?.pid, app.pid);
const rwFd = secure.open('/ruang/rahasia.txt', 'rw');
assert.ok(rwFd >= 3, 'mode rw membutuhkan hak baca dan tulis');
assert.equal(secure.read(rwFd, 4)?.length, 4);
assert.equal(secure.close(rwFd), true);
const appendFd = secure.open('/ruang/rahasia.txt', 'a');
assert.ok(appendFd >= 3, 'mode append yang readable membutuhkan hak baca dan tulis');
assert.equal(secure.read(appendFd, 4)?.length, 4);
assert.equal(secure.seek(appendFd, 0, 'set'), 0, 'descriptor append tetap dapat mengatur posisi baca');
assert.equal(secure.write(appendFd, new TextEncoder().encode('!')), 1,
  'penulisan append harus tetap menuju EOF walau posisi descriptor dipindah');
assert.equal(secure.close(appendFd), true);
const verifikasiAppendFd = secure.open('/ruang/rahasia.txt', 'r');
assert.ok(verifikasiAppendFd >= 3);
assert.equal(new TextDecoder().decode(secure.read(verifikasiAppendFd, 8)!), 'baru!',
  'mode append tidak boleh menimpa byte awal berkas');
assert.equal(secure.close(verifikasiAppendFd), true);

assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.process_terminate(app.pid), true);
assert.equal(manager.has_capability(app.pid, 'filesystem.read', '/ruang/rahasia.txt'), false,
  'seluruh kapabilitas harus dicabut otomatis saat proses diterminasi');
assert.equal(secure.open('/ruang/rahasia.txt', 'r'), -1,
  'proses yang sudah berakhir tidak boleh membuka berkas melalui VFS');
assert.equal(secure.mkdir('/ruang/setelah-terminasi'), false,
  'proses yang sudah berakhir tidak boleh membuat direktori melalui VFS');
assert.equal(vfs.getOpenHandlesCount(app.pid), 0, 'descriptor ditutup otomatis saat proses diterminasi');
 
// Fase 529: batas keamanan juga ditegakkan pada VFS inti, bukan hanya adapter.
for (const unsafePath of [
  'ruang/rahasia.txt',
  '/ruang/../rahasia.txt',
  '/ruang\\rahasia.txt',
  '/ruang\u0001rahasia.txt',
  '/ruang\u007frahasia.txt',
  '/ruang\u0000rahasia.txt',
]) {
  assert.equal(vfs.resolve(unsafePath), null, `VFS inti menolak jalur tidak aman: ${JSON.stringify(unsafePath)}`);
}
assert.equal(vfs.resolve('/' + 'x'.repeat(4096)), null, 'VFS inti menolak jalur di atas 4096 byte');
assert.equal(vfs.resolve('/' + 'x'.repeat(256)), null, 'VFS inti menolak segmen di atas 255 byte');
assert.equal(vfs.resolve('/' + 'é'.repeat(128)), null, 'VFS inti menghitung panjang segmen dalam byte UTF-8');
assert.equal(vfs.mount('/bad/../mount', new RamFS()), false, 'mount menolak prefix traversal');
assert.equal(vfs.mount('/bad\\mount', new RamFS()), false, 'mount menolak separator asing');

const coreFd = vfs.open('/ruang/rahasia.txt', 'rw');
assert.ok(coreFd >= 3);
assert.equal(vfs.read(coreFd, -1), null, 'VFS inti menolak panjang baca negatif');
assert.equal(vfs.read(coreFd, 1024 * 1024 + 1), null, 'VFS inti membatasi baca 1 MiB');
assert.equal(vfs.write(coreFd, new Uint8Array(1024 * 1024 + 1)), -1, 'VFS inti membatasi tulis 1 MiB');
assert.equal(vfs.write(coreFd, 'bukan-byte' as unknown as Uint8Array), -1, 'VFS inti menolak tipe data tulis salah');
assert.equal(vfs.seek(coreFd, 0, 'invalid' as 'set'), -1, 'VFS inti menolak mode seek tidak dikenal');
assert.equal(vfs.close(coreFd), true);

console.log('[LULUS] Fase 529: batas input VFS inti dan adapter, pencabutan izin, serta fail-closed selesai.');
