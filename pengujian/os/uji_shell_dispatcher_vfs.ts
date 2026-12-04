/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji dispatcher shell yang terhubung ke VFS.
 */
import assert from 'node:assert/strict';
import { RamFS, VirtualFileSystem, uraikanPerintahShell, buatSesiShell, jalankanPerintahShell, type ShellOperation } from '../../src/runtime/os/index.js';

const vfs = new VirtualFileSystem();
const fs = new RamFS();
assert.equal(vfs.mount('/', fs), true);
assert.equal(vfs.mkdir('/rumah'), true);
assert.equal(vfs.mkdir('/rumah/dokumen'), true);
const fd = vfs.open('/rumah/dokumen/catatan.txt', 'w');
assert.ok(fd >= 0);
assert.equal(vfs.write(fd, new TextEncoder().encode('NUSANTARA')), 9);
assert.equal(vfs.close(fd), true);

const izinDitolak: string[] = [];
const sesi = buatSesiShell('/rumah');
const opsi = {
  vfs,
  izinkan: (operasi: string, jalur: string) => {
    if (jalur === '/rahasia') { izinDitolak.push(operasi); return false; }
    return true;
  },
  konfirmasi: () => true,
};

function jalankan(input: string) {
  const hasilParse = uraikanPerintahShell(input);
  assert.equal(hasilParse.ok, true, 'parser menerima: ' + input);
  if (!hasilParse.ok) throw new Error(hasilParse.message);
  return jalankanPerintahShell(hasilParse, sesi, opsi);
}

assert.equal(jalankan('lokasi').output, '/rumah');
assert.equal(jalankan('daftar berkas dokumen').ok, true);
assert.equal(jalankan('masuk dokumen').ok, true);
assert.equal(sesi.direktoriKerja, '/rumah/dokumen');
assert.equal(jalankan('lokasi').output, '/rumah/dokumen');
assert.equal(jalankan('cari catatan /rumah').ok, true);
assert.equal(jalankan('salin catatan.txt salinan.txt').ok, true);
assert.equal(jalankan('salin catatan.txt salinan.txt').code, 'SUDAH_ADA');
assert.equal(new TextDecoder().decode(vfs.resolve('/rumah/dokumen/salinan.txt')!.fs.read('/rumah/dokumen/salinan.txt', 0, 32)!), 'NUSANTARA');
assert.equal(jalankan('pindah salinan.txt arsip.txt').ok, true);
assert.equal(vfs.stat('/rumah/dokumen/salinan.txt'), null);
assert.equal(new TextDecoder().decode(vfs.resolve('/rumah/dokumen/arsip.txt')!.fs.read('/rumah/dokumen/arsip.txt', 0, 32)!), 'NUSANTARA');
assert.equal(jalankan('pindah arsip.txt catatan.txt').code, 'SUDAH_ADA');
assert.equal(vfs.stat('/rumah/dokumen/arsip.txt')?.type, 'regular');
assert.equal(jalankan('buat folder baru').ok, true);
assert.equal(jalankan('buat folder baru').code, 'SUDAH_ADA');
assert.equal(jalankan('hapus berkas catatan.txt').ok, true);
assert.equal(vfs.stat('/rumah/dokumen/catatan.txt'), null);

const sesiTerkunci = buatSesiShell('/');
const parseRahasia = uraikanPerintahShell('daftar berkas /rahasia');
assert.equal(parseRahasia.ok, true);
if (parseRahasia.ok) {
  const hasil = jalankanPerintahShell(parseRahasia, sesiTerkunci, opsi);
  assert.equal(hasil.code, 'TIDAK_DIIJINKAN');
}
assert.ok(izinDitolak.includes('baca'));

const konfirmasiTidak = uraikanPerintahShell('matikan');
assert.equal(konfirmasiTidak.ok, true);
if (konfirmasiTidak.ok) {
  const hasil = jalankanPerintahShell(konfirmasiTidak, sesi, { ...opsi, konfirmasi: () => false, matikan: () => 'tidak boleh dipanggil' });
  assert.equal(hasil.code, 'KONFIRMASI_DITOLAK');
}

const pindah = uraikanPerintahShell('pindah a b');
assert.equal(pindah.ok, true);
if (pindah.ok) assert.equal(jalankanPerintahShell(pindah, sesi, opsi).code, 'TIDAK_DITEMUKAN');

const sumberLintas = vfs.resolve('/rumah/dokumen/arsip.txt')!;
const fsLain = new RamFS();
const vfsLintas = new VirtualFileSystem();
assert.equal(vfsLintas.mount('/', fs), true);
assert.equal(vfsLintas.mount('/media', fsLain), true);
assert.equal(vfsLintas.mkdir('/media/tujuan'), true);
assert.equal(vfsLintas.rename('/rumah/dokumen/arsip.txt', '/media/tujuan/arsip.txt'), false);
assert.equal(sumberLintas.fs.stat(sumberLintas.relPath)?.type, 'regular');
const izinPindahDitolak = uraikanPerintahShell('pindah arsip.txt cadangan.txt');
assert.equal(izinPindahDitolak.ok, true);
if (izinPindahDitolak.ok) {
  const hasil = jalankanPerintahShell(izinPindahDitolak, sesi, { ...opsi, izinkan: (operasi: ShellOperation) => operasi !== 'pindah-tujuan' });
  assert.equal(hasil.code, 'TIDAK_DIIJINKAN');
}

const proses = uraikanPerintahShell('daftar proses');
assert.equal(proses.ok, true);
if (proses.ok) assert.equal(jalankanPerintahShell(proses, sesi, opsi).code, 'LAYANAN_TIDAK_TERSEDIA');

const daftarProsesTerkunci = uraikanPerintahShell('daftar proses');
assert.equal(daftarProsesTerkunci.ok, true);
if (daftarProsesTerkunci.ok) {
  const hasil = jalankanPerintahShell(daftarProsesTerkunci, sesi, { ...opsi, izinkan: (operasi: ShellOperation, jalur: string) => operasi !== 'lihat-proses' && opsi.izinkan(operasi, jalur), daftarProses: () => 'rahasia' });
  assert.equal(hasil.code, 'TIDAK_DIIJINKAN');
}

console.log('[LULUS] Uji dispatcher shell VFS selesai.');
