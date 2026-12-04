/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji kapabilitas proses dan adapter otorisasi shell.
 */
import assert from 'node:assert/strict';
import {
  ProcessManager,
  RamFS,
  VirtualFileSystem,
  uraikanPerintahShell,
  buatSesiShell,
  jalankanPerintahShell,
  buatPemeriksaIzinShellDariProses,
} from '../../src/runtime/os/index.js';

const tanpaIdentitas = new ProcessManager();
const targetTanpaIdentitas = tanpaIdentitas.process_create('tanpa-otoritas');
assert.equal(tanpaIdentitas.grant_capability(targetTanpaIdentitas.pid, 'filesystem.read', '/'), false, 'tanpa provider identitas, grant harus ditolak');

let pidAktif = -1;
const konteksAplikasi = new ProcessManager(() => pidAktif);
const aplikasi = konteksAplikasi.process_create('aplikasi-tidak-tepercaya');
pidAktif = aplikasi.pid;
assert.equal(konteksAplikasi.grant_capability(aplikasi.pid, 'filesystem.read', '/'), false, 'proses aplikasi tidak boleh memberi kapabilitas');
assert.equal(konteksAplikasi.revoke_capability(aplikasi.pid, 'filesystem.read', '/'), false, 'proses aplikasi tidak boleh mencabut kapabilitas');

const manager = new ProcessManager(() => 0);
const proses = manager.process_create('aplikasi-uji', 0);
const pid = proses.pid;

assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen/a.txt'), false);
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), false, 'grant duplikat ditolak');
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen/a.txt'), true);
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen-lain/a.txt'), false, 'batas direktori harus memakai batas segmen');
assert.equal(manager.has_capability(pid, 'filesystem.read', '/dokumen/../rahasia'), false, 'path traversal ditolak');
assert.equal(manager.grant_capability(pid, 'filesystem.create', '/dokumen'), true);

const izinkan = buatPemeriksaIzinShellDariProses(manager, pid);
assert.equal(izinkan('baca', '/dokumen/a.txt'), true);
assert.equal(izinkan('telusuri', '/dokumen'), false);
assert.equal(izinkan('buat', '/dokumen/baru'), true);
assert.equal(izinkan('hapus', '/dokumen/a.txt'), false);
assert.equal(izinkan('salin-sumber', '/dokumen/a.txt'), true);
assert.equal(izinkan('salin-tujuan', '/dokumen/salinan.txt'), false);
assert.equal(manager.revoke_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(izinkan('baca', '/dokumen/a.txt'), false);

assert.equal(manager.grant_capability(pid, 'filesystem.traverse', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'filesystem.move', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'system.power', '/'), true);
assert.equal(izinkan('pindah-sumber', '/dokumen/a.txt'), true);
assert.equal(izinkan('matikan', '/'), true);

// Integrasi end-to-end: adapter kapabilitas benar-benar mengendalikan dispatcher dan VFS.
const vfs = new VirtualFileSystem();
const ramfs = new RamFS();
assert.equal(vfs.mount('/', ramfs), true);
assert.equal(vfs.mkdir('/dokumen'), true);
const sesiShell = buatSesiShell('/');
assert.equal(manager.revoke_capability(pid, 'filesystem.create', '/dokumen'), true);
const izinShell = buatPemeriksaIzinShellDariProses(manager, pid);
const opsiShell = { vfs, izinkan: izinShell, konfirmasi: () => true };
function jalankan(input: string) {
  const parsed = uraikanPerintahShell(input);
  assert.equal(parsed.ok, true, 'parser menerima ' + input);
  if (!parsed.ok) throw new Error(parsed.message);
  return jalankanPerintahShell(parsed, sesiShell, opsiShell);
}
assert.equal(jalankan('daftar berkas /dokumen').code, 'TIDAK_DIIJINKAN');
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/dokumen'), true);
assert.equal(manager.grant_capability(pid, 'filesystem.traverse', '/dokumen'), true);
assert.equal(jalankan('daftar berkas /dokumen').ok, true);
assert.equal(jalankan('buat folder /dokumen/sub').code, 'TIDAK_DIIJINKAN');
assert.equal(manager.grant_capability(pid, 'filesystem.create', '/dokumen'), true);
assert.equal(jalankan('buat folder /dokumen/sub').ok, true);
assert.equal(jalankan('masuk /dokumen').ok, true);

manager.process_exit(pid, 0);
assert.equal(manager.has_capability(pid, 'system.power', '/'), false, 'proses zombie tidak boleh memakai kapabilitas');
assert.equal(await manager.process_wait(pid), 0, 'proses zombie dapat direap');
assert.equal(manager.has_capability(pid, 'filesystem.create', '/dokumen'), false, 'proses terminated tidak boleh memakai kapabilitas');
assert.equal(manager.grant_capability(pid, 'filesystem.read', '/'), false, 'proses terminated tidak boleh menerima grant');

assert.equal(manager.grant_capability(0, 'system.inspect', '/'), true, 'kernel dapat memiliki kapabilitas eksplisit');
assert.equal(manager.has_capability(0, 'system.inspect', '/'), true);
assert.equal(manager.grant_capability(99999, 'filesystem.read', '/'), false, 'PID yang tidak ada ditolak');

console.log('[LULUS] Uji kapabilitas proses dan adapter shell selesai.');
