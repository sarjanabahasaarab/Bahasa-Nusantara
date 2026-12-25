/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji parser perintah shell NUSANTARA — Bahasa Indonesia sebagai nama kanonis.
 */
import assert from 'node:assert/strict';
import {
  BATAS_PANJANG_PERINTAH,
  daftarPerintahShell,
  uraikanPerintahShell,
} from '../../src/runtime/os/index.js';

let passed = 0;
function testCase(name: string, run: () => void): void {
  run();
  passed += 1;
  console.log('[LULUS] ' + name);
}

console.log('=== UJI PARSER SHELL NUSANTARA ===');

testCase('daftar perintah memakai nama kanonis Bahasa Indonesia', () => {
  const names = daftarPerintahShell().map((item) => item.nama);
  assert.ok(names.includes('bantuan'));
  assert.ok(names.includes('daftar berkas'));
  assert.ok(names.includes('info sistem'));
  assert.ok(names.includes('matikan'));
});

testCase('mengurai perintah satu kata dan argumen', () => {
  const result = uraikanPerintahShell('masuk "/rumah saya"');
  assert.equal(result.ok, true);
  if (result.ok) {
    assert.equal(result.command.id, 'masuk');
    assert.deepEqual(result.args, ['/rumah saya']);
  }
});

testCase('mendukung perintah kanonis dua kata', () => {
  const result = uraikanPerintahShell('buat folder dokumen');
  assert.equal(result.ok, true);
  if (result.ok) {
    assert.equal(result.command.id, 'buat-folder');
    assert.deepEqual(result.args, ['dokumen']);
  }
});

testCase('mendukung alias Inggris untuk kompatibilitas', () => {
  const result = uraikanPerintahShell('ls /dokumen', { izinkanAliasKompatibilitas: true });
  assert.equal(result.ok, true);
  if (result.ok) assert.equal(result.command.id, 'daftar-berkas');
});

testCase('mode standar hanya menerima perintah kanonis Bahasa Indonesia', () => {
  for (const input of ['help', 'ls /', 'mkdir dokumen', 'pwd', 'shutdown']) {
    const result = uraikanPerintahShell(input);
    assert.equal(result.ok, false, 'Alias asing harus nonaktif secara bawaan: ' + input);
    if (!result.ok) assert.equal(result.code, 'PERINTAH_TIDAK_DIKENAL');
  }
});

testCase('mendukung alias kompatibilitas yang terdiri dari tiga kata', () => {
  const result = uraikanPerintahShell('where am i', { izinkanAliasKompatibilitas: true });
  assert.equal(result.ok, true);
  if (result.ok) assert.equal(result.command.id, 'lokasi');
});

testCase('nama perintah kanonis tidak peka kapitalisasi', () => {
  const result = uraikanPerintahShell('DAFTAR BERKAS /');
  assert.equal(result.ok, true);
  if (result.ok) assert.equal(result.command.id, 'daftar-berkas');
});

testCase('menghormati tanda kutip tunggal dan ganda', () => {
  const single = uraikanPerintahShell("cari 'laporan akhir'");
  const double = uraikanPerintahShell('cari "laporan akhir"');
  assert.equal(single.ok, true);
  assert.equal(double.ok, true);
  if (single.ok && double.ok) {
    assert.deepEqual(single.args, ['laporan akhir']);
    assert.deepEqual(double.args, ['laporan akhir']);
  }
});

testCase('mengizinkan escape terbatas tanpa ekspansi shell', () => {
  const result = uraikanPerintahShell('cari "nama\\"berkas"');
  assert.equal(result.ok, true);
  if (result.ok) assert.deepEqual(result.args, ['nama"berkas']);
});

testCase('perintah yang mengubah atau menghentikan sistem wajib konfirmasi', () => {
  for (const input of ['hapus berkas catatan.txt', 'pindah asal tujuan', 'matikan', 'mulai ulang']) {
    const result = uraikanPerintahShell(input);
    assert.equal(result.ok, true);
    if (result.ok) assert.equal(result.perluKonfirmasi, true);
  }
});

testCase('perintah baca tidak meminta konfirmasi', () => {
  const result = uraikanPerintahShell('daftar berkas /');
  assert.equal(result.ok, true);
  if (result.ok) assert.equal(result.perluKonfirmasi, false);
});

testCase('menolak pipeline, pengalihan, dan rangkaian perintah', () => {
  for (const input of ['daftar berkas | hapus berkas x', 'cari x > hasil', 'status; matikan']) {
    const result = uraikanPerintahShell(input);
    assert.equal(result.ok, false);
    if (!result.ok) assert.equal(result.code, 'OPERATOR_TIDAK_DIDUKUNG');
  }
});

testCase('menolak kutip tidak berpasangan dan escape tidak sah', () => {
  assert.equal(uraikanPerintahShell('cari "belum selesai').ok, false);
  const escape = uraikanPerintahShell('cari x\\q');
  assert.equal(escape.ok, false);
  if (!escape.ok) assert.equal(escape.code, 'ESCAPE_TIDAK_SAH');
});

testCase('menolak input kosong, karakter kendali, dan input terlalu panjang', () => {
  assert.equal(uraikanPerintahShell('   ').ok, false);
  const control = uraikanPerintahShell('status\u0001matikan');
  assert.equal(control.ok, false);
  if (!control.ok) assert.equal(control.code, 'KARAKTER_KENDALI');
  const multiline = uraikanPerintahShell('status\nmatikan');
  const tab = uraikanPerintahShell('status\tmatikan');
  assert.equal(tab.ok, false);
  if (!tab.ok) assert.equal(tab.code, 'KARAKTER_KENDALI');
  assert.equal(multiline.ok, false);
  if (!multiline.ok) assert.equal(multiline.code, 'KARAKTER_KENDALI');
  const long = uraikanPerintahShell('x'.repeat(BATAS_PANJANG_PERINTAH + 1));
  assert.equal(long.ok, false);
  if (!long.ok) assert.equal(long.code, 'INPUT_TERLALU_PANJANG');
});

testCase('menolak nama perintah yang tidak terdaftar dan argumen salah', () => {
  assert.equal(uraikanPerintahShell('exec program').ok, false);
  const wrong = uraikanPerintahShell('salin hanya-satu');
  assert.equal(wrong.ok, false);
  if (!wrong.ok) assert.equal(wrong.code, 'JUMLAH_ARGUMEN_TIDAK_SAH');
});

console.log('Hasil uji parser shell: LULUS=' + passed + ', GAGAL=0');
