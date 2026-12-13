import assert from 'node:assert/strict';
import { statusCadanganKunciAuditNAS } from '../../src/desktop/settings/layanan-riwayat-audit-nas';

async function utama() {
  const waktu = '2026-12-13T03:00:00.000Z';
  let respons: unknown = { berhasil: true, tersedia: true, terakhirDisimpanPada: waktu, idKunci: 'kunci-utama', ukuranByte: 2048, pesan: 'Tersedia.' };
  const nas = {
    async riwayatAudit() { return { berhasil: true, entri: [] }; },
    async statusCadanganKunciArsipAudit() { return respons; },
  };
  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: { versiApi: 1, nas } } });
  const ada = await statusCadanganKunciAuditNAS();
  assert.equal(ada.tersedia, true);
  assert.equal(ada.terakhirDisimpanPada, waktu);
  assert.equal(ada.idKunci, 'kunci-utama');
  assert.equal(ada.ukuranByte, 2048);
  respons = { berhasil: true, tersedia: false, terakhirDisimpanPada: null, idKunci: null, ukuranByte: null, pesan: 'Belum ada.' };
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  respons = { berhasil: true, tersedia: true, terakhirDisimpanPada: 'kemarin', idKunci: 'kunci-utama', ukuranByte: 2048 };
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  respons = { berhasil: true, tersedia: true, terakhirDisimpanPada: waktu, idKunci: '../rahasia', ukuranByte: 2048 };
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  respons = { berhasil: true, tersedia: true, terakhirDisimpanPada: waktu, idKunci: 'kunci-utama', ukuranByte: 20000 };
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  respons = { berhasil: false, tersedia: true };
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: { versiApi: 2, nas } } });
  assert.equal((await statusCadanganKunciAuditNAS()).tersedia, false);
  console.log('Fase 363: 7 pemeriksaan status cadangan kunci lulus.');
}
void utama();
