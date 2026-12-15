import assert from 'node:assert/strict';
import {
  aktifkanKunciArsipAuditNAS,
  buatKunciArsipAuditNAS,
  statusSiklusKunciAuditNAS,
  periksaKompatibilitasArsipAuditNAS,
} from '../../src/desktop/settings/layanan-riwayat-audit-nas';

async function utama() {
  let aktif = 'key-awal';
  let izin = true;
  let dibuat = 0;
  const host = {
    versiApi: 1,
    nas: {
      async riwayatAudit() { return { berhasil: true, entri: [] }; },
      async periksaKompatibilitasArsipAudit() { return { berhasil: true, kompatibel: true, jumlahArsip: 2, jumlahTerverifikasi: 2, jumlahGagal: 0, gagal: [], pesan: 'Semua arsip kompatibel.' }; },
      async statusSiklusKunciArsipAudit() {
        return izin ? { berhasil: true, idAktif: aktif } : { berhasil: false, pesan: 'Izin administrator ditolak.' };
      },
      async buatKunciArsipAudit() {
        if (!izin) return { berhasil: false, pesan: 'Izin ditolak.' };
        dibuat += 1; aktif = 'key-baru-' + dibuat;
        return { berhasil: true, id: aktif, pesan: 'Kunci baru diaktifkan.' };
      },
      async aktifkanKunciArsipAudit(input: { id: string }) {
        if (!izin) return { berhasil: false, pesan: 'Izin ditolak.' };
        if (input.id !== 'key-lama') return { berhasil: false, pesan: 'Kunci tidak ditemukan.' };
        aktif = input.id;
        return { berhasil: true, id: aktif, pesan: 'Kunci lama diaktifkan.' };
      },
    },
  };
  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: host } });

  const cekArsip = await periksaKompatibilitasArsipAuditNAS();
  assert.equal(cekArsip.tersedia, true);
  assert.equal(cekArsip.kompatibel, true);
  assert.equal(cekArsip.jumlahTerverifikasi, 2);

  const awal = await statusSiklusKunciAuditNAS();
  assert.equal(awal.tersedia, true);
  assert.equal(awal.idAktif, 'key-awal');

  const baru = await buatKunciArsipAuditNAS();
  assert.equal(baru.berhasil, true);
  assert.equal(baru.id, 'key-baru-1');

  const aktivasi = await aktifkanKunciArsipAuditNAS('key-lama');
  assert.equal(aktivasi.berhasil, true);
  assert.equal((await statusSiklusKunciAuditNAS()).idAktif, 'key-lama');

  assert.equal((await aktifkanKunciArsipAuditNAS('../jalur')).berhasil, false);
  izin = false;
  assert.equal((await statusSiklusKunciAuditNAS()).tersedia, false);
  assert.equal((await buatKunciArsipAuditNAS()).berhasil, false);
  assert.equal((await aktifkanKunciArsipAuditNAS('key-lama')).berhasil, false);

  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: { versiApi: 2, nas: host.nas } } });
  assert.equal((await statusSiklusKunciAuditNAS()).tersedia, false);
  console.log('Fase 359/360: 13 pemeriksaan UI siklus kunci dan kompatibilitas arsip lulus.');
}
void utama();
