import { strict as assert } from 'node:assert';
import { evaluasiKelayakanPemasangan, type BuktiKeamananPemasangan, type ManifestPaketTerpadu } from '../../src/desktop/settings/mesin-pemasangan-terpadu';

const paket: ManifestPaketTerpadu = {
  id: 'linux.deb.contoh', nama: 'Contoh', platformAsal: 'linux', format: 'deb',
  platformTarget: 'linux', ukuranByte: 1024, sha256: 'a'.repeat(64), sumber: 'repositori-terpercaya',
};
const aman: BuktiKeamananPemasangan = {
  adapterTersedia: true, sumberDipercaya: true, tandaTanganTerverifikasi: true,
  hashTerverifikasi: true, pemilihBerkasNative: true, administratorMenyetujui: true,
  direktoriTujuanTerlindungi: true, auditPersistenSiap: true, pemulihanSiap: true,
};
const lulus = evaluasiKelayakanPemasangan(paket, aman, 'linux');
assert.equal(lulus.diizinkan, true, 'Paket hanya lolos jika seluruh bukti keamanan lengkap');
assert.deepEqual(lulus.alasan, []);
for (const kunci of Object.keys(aman) as Array<keyof BuktiKeamananPemasangan>) {
  const bukti = { ...aman, [kunci]: false };
  const hasil = evaluasiKelayakanPemasangan(paket, bukti, 'linux');
  assert.equal(hasil.diizinkan, false, kunci + ' wajib menolak pemasangan');
  assert.ok(hasil.alasan.length > 0);
}
assert.equal(evaluasiKelayakanPemasangan({ ...paket, sha256: 'abc' }, aman, 'linux').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan({ ...paket, ukuranByte: 0 }, aman, 'linux').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan({ ...paket, platformTarget: 'windows' }, aman, 'linux').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan({ ...paket, platformAsal: 'windows' }, aman, 'linux').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan({ ...paket, platformAsal: 'android', format: 'aab', platformTarget: 'android' }, aman, 'android').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan({ ...paket, format: 'tidak-diketahui' }, aman, 'linux').diizinkan, false);
assert.equal(evaluasiKelayakanPemasangan(paket, aman, 'windows').diizinkan, false);
console.log('Fase 405 — kontrak keamanan mesin pemasangan terpadu: LULUS (20 pemeriksaan).');
