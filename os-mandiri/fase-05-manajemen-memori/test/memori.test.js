import test from 'node:test';
import assert from 'node:assert/strict';
import { validasiPetaMemori, buatPengelolaMemori, validasiPemetaanVirtual } from '../src/memori.js';
const peta = [
  { dasar: 0, ukuran: 0x100000, jenis: 'cadangan' },
  { dasar: 0x100000, ukuran: 0x8000, jenis: 'tersedia' },
  { dasar: 0x108000, ukuran: 0x4000, jenis: 'kernel' }
];

test('peta memori valid diterima', () => assert.equal(validasiPetaMemori(peta).valid, true));
test('peta kosong ditolak', () => assert.equal(validasiPetaMemori([]).valid, false));
test('wilayah tumpang tindih ditolak', () => assert.equal(validasiPetaMemori([{dasar:0,ukuran:8192,jenis:'tersedia'},{dasar:4096,ukuran:4096,jenis:'kernel'}]).valid, false));
test('jenis wilayah asing ditolak', () => assert.equal(validasiPetaMemori([{dasar:0,ukuran:4096,jenis:'asing'}]).valid, false));
test('ukuran nol ditolak', () => assert.equal(validasiPetaMemori([{dasar:0,ukuran:0,jenis:'tersedia'}]).valid, false));
test('ukuran halaman salah ditolak', () => assert.equal(validasiPetaMemori(peta, 0).valid, false));
test('alokasi mengambil halaman tersedia', () => {
 const m=buatPengelolaMemori(peta); const a=m.alokasikan();
 assert.equal(a.berhasil,true); assert.equal(a.alamatDasar,0x100000);
});
test('wilayah cadangan tidak dialokasikan', () => {
 const m=buatPengelolaMemori(peta); const a=m.alokasikan();
 assert.ok(a.alamatDasar >= 0x100000);
});
test('alokasi beberapa halaman berurutan', () => assert.equal(buatPengelolaMemori(peta).alokasikan(2).berhasil,true));
test('alokasi gagal jika memori tidak cukup', () => assert.equal(buatPengelolaMemori(peta).alokasikan(99).berhasil,false));
test('jumlah alokasi nol ditolak', () => assert.equal(buatPengelolaMemori(peta).alokasikan(0).berhasil,false));
test('halaman dapat dilepaskan kembali', () => {
 const m=buatPengelolaMemori(peta); const a=m.alokasikan(2); assert.equal(m.lepaskan(a.alamatDasar,2).berhasil,true);
 assert.equal(m.statistik().halamanBebas,8);
});
test('pelepasan ganda ditolak', () => {
 const m=buatPengelolaMemori(peta); const a=m.alokasikan(); m.lepaskan(a.alamatDasar);
 assert.equal(m.lepaskan(a.alamatDasar).berhasil,false);
});
test('alamat pelepasan tidak selaras ditolak', () => assert.equal(buatPengelolaMemori(peta).lepaskan(1).berhasil,false));
test('pemetaan virtual valid diterima', () => assert.equal(validasiPemetaanVirtual([{virtual:0x400000,fisik:0x100000,ukuran:4096,izin:['baca']}]).valid,true));
test('pemetaan tidak selaras ditolak', () => assert.equal(validasiPemetaanVirtual([{virtual:1,fisik:0x100000,ukuran:4096,izin:['baca']}]).valid,false));
test('izin W+X ditolak', () => assert.equal(validasiPemetaanVirtual([{virtual:0x400000,fisik:0x100000,ukuran:4096,izin:['tulis','eksekusi']}]).valid,false));
test('izin asing ditolak', () => assert.equal(validasiPemetaanVirtual([{virtual:0x400000,fisik:0x100000,ukuran:4096,izin:['hapus']}]).valid,false));
test('rentang virtual tumpang tindih ditolak', () => assert.equal(validasiPemetaanVirtual([{virtual:0x400000,fisik:0x100000,ukuran:8192,izin:['baca']},{virtual:0x401000,fisik:0x200000,ukuran:4096,izin:['baca']}]).valid,false));
test('rentang fisik tumpang tindih ditolak', () => assert.equal(validasiPemetaanVirtual([{virtual:0x400000,fisik:0x100000,ukuran:8192,izin:['baca']},{virtual:0x500000,fisik:0x101000,ukuran:4096,izin:['baca']}]).valid,false));
test('statistik mencatat pemakaian halaman', () => {
 const m=buatPengelolaMemori(peta); m.alokasikan(3); assert.equal(m.statistik().halamanTerpakai,3);
});
