/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji kapabilitas proses, konteks scheduler aktif, dan adapter otorisasi shell.
 */
import assert from 'node:assert/strict';
import { ProcessCapabilityRegistry } from '../../src/runtime/os/security/process-capabilities.js';
import { berikanKapabilitasProsesNAS } from '../../src/paket/nas-process-capabilities.js';
import {
  ProcessManager,
  ThreadState,
  KernelScheduler,
  RamFS,
  VirtualFileSystem,
  uraikanPerintahShell,
  buatSesiShell,
  jalankanPerintahShell,
  buatPemeriksaIzinShellDariProses,
  buatPenyediaPidAktifDariScheduler,
} from '../../src/runtime/os/index.js';

const senzaIdentita = new ProcessManager();
const targetSenzaIdentita = senzaIdentita.process_create('tanpa-otoritas');
assert.equal(senzaIdentita.grant_capability(targetSenzaIdentita.pid, 'filesystem.read', '/'), false, 'tanpa provider identitas, grant harus ditolak');
assert.throws(() => senzaIdentita.process_create('proses-kernel-palsu', 0, true), /bootstrap kernel/, 'aplikasi tidak dapat membuat proses kernel melalui API biasa');

const scheduler = new KernelScheduler();
const manager = new ProcessManager(buatPenyediaPidAktifDariScheduler(scheduler));
const proses = manager.process_create('aplikasi-uji', 0);
const pid = proses.pid;
assert.equal(manager.process_start(pid), true);
const kernelThread = manager.process_lookup(0)!.getAllThreads()[0];
const appThread = proses.getAllThreads()[0];
scheduler.addThread(kernelThread);

// Jalankan konteks kernel terlebih dahulu sebelum aplikasi masuk ready queue.
assert.equal(scheduler.schedule()?.pid, 0);
scheduler.addThread(appThread);
assert.equal(manager.get_current_process_id(), 0);
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), false, 'grant duplikat ditolak');
assert.equal(manager.grant_capability(pid, 'filesystem.create', '/dokumen'), true);
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen/a.txt'), true);
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen-lain/a.txt'), false, 'batas direktori harus memakai batas segmen');
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen/../rahasia'), false, 'path traversal ditolak');

// Identitas berubah mengikuti thread yang dijadwalkan, bukan PID pilihan pemanggil.
const izinkan = buatPemeriksaIzinShellDariProses(manager);
assert.equal(scheduler.schedule()?.pid, pid);
assert.equal(manager.get_current_process_id(), pid);
assert.equal(izinkan('baca', '/dokumen/a.txt'), true);
assert.equal(izinkan('buat', '/dokumen/baru'), true);
assert.equal(izinkan('hapus', '/dokumen/a.txt'), false);
assert.equal(izinkan('salin-sumber', '/dokumen/a.txt'), true);
assert.equal(izinkan('salin-tujuan', '/dokumen/salinan.txt'), false);
assert.equal(manager.grant_capability(pid, 'filesystem.delete', '/dokumen'), false, 'aplikasi tidak boleh memberi kapabilitas');
assert.equal(manager.revoke_capability(pid, 'filesystem.read', '/dokumen'), false, 'aplikasi tidak boleh mencabut kapabilitas');

// Proses aplikasi memblokir saat masuk kernel; idle kernel lalu menangani pencabutan hak.
appThread.state = ThreadState.BLOCKED;
assert.equal(scheduler.schedule()?.pid, 0);
assert.equal(manager.revoke_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(izinkan('baca', '/dokumen/a.txt'), false);

// Aplikasi kembali runnable setelah syscall selesai.
appThread.state = ThreadState.READY;
scheduler.addThread(appThread);
assert.equal(scheduler.schedule()?.pid, pid);

// Integrasi NAS -> ProcessManager: hanya izin VFS yang sudah memiliki enforcement yang diberikan.
appThread.state = ThreadState.BLOCKED;
assert.equal(scheduler.schedule()?.pid, 0, 'grant NAS hanya boleh dilakukan saat konteks kernel aktif');
const prosesNAS = manager.process_create('nas-halo', 0);
assert.equal(manager.process_start(prosesNAS.pid), true);
const izinNASBelumDidukung = berikanKapabilitasProsesNAS(
  manager, prosesNAS.pid, ['berkas-baca', 'jaringan'], '/aplikasi/halo',
);
assert.equal(izinNASBelumDidukung.sukses, false, 'izin jaringan harus ditolak sampai adapter jaringan tersedia');
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.read', '/aplikasi/halo/utama.nusantara'), false,
  'penolakan izin campuran tidak boleh memberi sebagian hak');
const izinNAS = berikanKapabilitasProsesNAS(
  manager, prosesNAS.pid, ['berkas-baca', 'berkas-tulis'], '/aplikasi/halo',
);
assert.equal(izinNAS.sukses, true, 'izin berkas NAS dipetakan ke kapabilitas proses');
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.read', '/aplikasi/halo/utama.nusantara'), true);
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.write', '/aplikasi/halo/data.txt'), true);
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.create', '/aplikasi/halo/data.txt'), true);
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.read', '/aplikasi/halo-lain/rahasia'), false,
  'cakupan izin NAS tidak boleh meluas ke direktori saudara');
assert.deepEqual(berikanKapabilitasProsesNAS(manager, prosesNAS.pid, ['berkas-baca'], '/'),
  { sukses: false, kapabilitasDiberikan: [], pesan: 'Akar aplikasi harus berupa jalur absolut aman dan bukan akar sistem.' });
assert.equal(manager.process_terminate(prosesNAS.pid), true);
assert.equal(manager.has_capability(prosesNAS.pid, 'filesystem.read', '/aplikasi/halo/utama.nusantara'), false,
  'terminasi proses harus mencabut seluruh kapabilitas NAS');

// Integrasi end-to-end: pemberian hak hanya dilakukan saat konteks kernel aktif.
appThread.state = ThreadState.BLOCKED;
assert.equal(scheduler.schedule()?.pid, 0, 'kernel harus aktif sebelum memberi kapabilitas');
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'filesystem.traverse', '/dokumen'), true);
assert.equal(manager.has_capability(pid, 'filesystem.create', '/dokumen'), true, 'kapabilitas create yang telah diberikan tetap aktif');

// Aplikasi kembali berjalan setelah kernel selesai menyiapkan hak akses.
appThread.state = ThreadState.READY;
scheduler.addThread(appThread);
assert.equal(scheduler.schedule()?.pid, pid);
const vfs = new VirtualFileSystem();
const ramfs = new RamFS();
assert.equal(vfs.mount('/', ramfs), true);
assert.equal(vfs.mkdir('/dokumen'), true);
const sesiShell = buatSesiShell('/');
const opsiShell = { vfs, izinkan, konfirmasi: () => true };
function jalankan(input: string) {
  const parsed = uraikanPerintahShell(input);
  if (!parsed.ok) {
    throw new Error(`Perintah uji tidak valid: ${parsed.message}`);
  }
  return jalankanPerintahShell(parsed, sesiShell, opsiShell);
}
assert.equal(jalankan('daftar berkas /dokumen').ok, true);
assert.equal(jalankan('buat folder /dokumen/sub').ok, true);
assert.equal(jalankan('masuk /dokumen').ok, true);

// Proses yang dihentikan kehilangan semua hak; PID tidak dapat dipakai ulang untuk akses.
manager.process_exit(pid, 0);
assert.equal(appThread.state, ThreadState.TERMINATED, 'seluruh thread harus berstatus TERMINATED');
assert.equal(manager.has_capability(pid, 'filesystem.create', '/dokumen'), false);
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/'), false);
assert.equal(await manager.process_wait(pid), 0);
assert.equal(scheduler.schedule()?.pid, 0, 'scheduler beralih dari thread yang dihentikan ke kernel');
assert.equal(manager.get_current_process_id(), 0);

console.log('[LULUS] Uji kapabilitas proses dan konteks scheduler aktif selesai.');

/* Regresi lifecycle scheduler: TCB yang diterminasi tidak boleh kembali RUNNING. */
const lifecycleManager = new ProcessManager();
const firstLifecycleProcess = lifecycleManager.process_create('scheduler-first');
const secondLifecycleProcess = lifecycleManager.process_create('scheduler-second');
assert.equal(lifecycleManager.process_start(firstLifecycleProcess.pid), true);
assert.equal(lifecycleManager.process_start(secondLifecycleProcess.pid), true);
const lifecycleScheduler = new KernelScheduler();
const firstLifecycleThread = firstLifecycleProcess.getAllThreads()[0];
const secondLifecycleThread = secondLifecycleProcess.getAllThreads()[0];
lifecycleScheduler.addThread(firstLifecycleThread);
lifecycleScheduler.addThread(secondLifecycleThread);
assert.equal(lifecycleScheduler.schedule(), firstLifecycleThread);
assert.equal(lifecycleManager.process_terminate(secondLifecycleProcess.pid), true);
assert.equal(lifecycleScheduler.schedule(), firstLifecycleThread);
assert.equal(secondLifecycleThread.state, ThreadState.TERMINATED, 'thread di ready queue tidak boleh dihidupkan kembali');
assert.equal(lifecycleManager.process_terminate(firstLifecycleProcess.pid), true);
assert.equal(lifecycleScheduler.schedule(), null, 'scheduler harus menghapus currentThread yang telah diterminasi');
assert.equal(lifecycleScheduler.getCurrentThread(), null);
assert.equal(lifecycleScheduler.getThreadCount(), 0);

/* Metrik scheduler menghitung proses unik dan thread runnable, bukan sekadar boolean antrean. */
const metricsScheduler = new KernelScheduler();
const metricsManager = new ProcessManager();
const metricsProcessA = metricsManager.process_create('metrics-a');
const metricsProcessB = metricsManager.process_create('metrics-b');
const metricsThreadA1 = metricsProcessA.createThread(5);
const metricsThreadA2 = metricsProcessA.createThread(3);
const metricsThreadB1 = metricsProcessB.createThread(4);
metricsScheduler.addThread(metricsThreadA1);
metricsScheduler.addThread(metricsThreadA2);
metricsScheduler.addThread(metricsThreadB1);
assert.equal(metricsScheduler.getThreadCount(), 3);
assert.equal(metricsScheduler.getProcessCount(), 2, 'dua proses dengan tiga thread harus dihitung sebagai dua proses');
assert.equal(metricsScheduler.schedule(), metricsThreadA1);
assert.equal(metricsScheduler.getThreadCount(), 3, 'thread aktif dan antrean runnable dihitung bersama');
metricsThreadA2.state = ThreadState.TERMINATED;
assert.equal(metricsScheduler.getThreadCount(), 2, 'entri antrean stale tidak dihitung sebagai thread runnable');
assert.equal(metricsScheduler.getProcessCount(), 2, 'proses A tetap runnable karena thread A1 sedang aktif');
metricsThreadB1.state = ThreadState.TERMINATED;
assert.equal(metricsScheduler.getThreadCount(), 1);
assert.equal(metricsScheduler.getProcessCount(), 1);
metricsThreadA1.state = ThreadState.TERMINATED;
assert.equal(metricsScheduler.getThreadCount(), 0);
assert.equal(metricsScheduler.getProcessCount(), 0);


/* Validasi runtime registry: API tetap fail-closed meski dipanggil dari JavaScript atau input tak tepercaya. */
const registry = new ProcessCapabilityRegistry();
assert.equal(registry.grant(7, 'filesystem.read', '/data'), true);
assert.equal(registry.has(7, 'filesystem.read', '/data/file.txt'), true);
assert.equal(registry.has(-1, 'filesystem.read', '/data/file.txt'), false);
assert.equal(registry.has(1.5, 'filesystem.read', '/data/file.txt'), false);
assert.equal(registry.has(Number.MAX_SAFE_INTEGER + 1, 'filesystem.read', '/data/file.txt'), false);
assert.equal(registry.revoke(-1, 'filesystem.read', '/data'), false);
assert.equal(registry.revoke(7, 'filesystem.read', '/data/../'), false);
assert.equal(registry.grant(8, 'filesystem.root' as never, '/'), false,
  'kapabilitas di luar daftar resmi harus ditolak saat runtime');
assert.equal(registry.has(7, 'filesystem.root' as never, '/data/file.txt'), false);
assert.equal(registry.revoke(7, 'filesystem.root' as never, '/data'), false);
registry.revokeAll(-1);
assert.equal(registry.has(7, 'filesystem.read', '/data/file.txt'), true,
  'revokeAll dengan PID tidak valid tidak boleh menghapus grant proses lain');
registry.revokeAll(7);
assert.equal(registry.has(7, 'filesystem.read', '/data/file.txt'), false);
console.log('[LULUS] Uji validasi input registry kapabilitas selesai.');
