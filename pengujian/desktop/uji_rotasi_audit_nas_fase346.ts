import assert from 'node:assert/strict';
import {
  buatArsipJurnalAuditNAS,
  verifikasiArsipJurnalAuditNAS,
  pulihkanEkorJurnalAuditNAS,
  rotasiJurnalAuditNAS,
} from '../../src/host/paket/audit-paket-nas-rotasi';

async function utama() {
  const jurnal = '{"versi":1,"hash":"a"}\\n{"versi":1,"hash":"b"}\\n';
  const verifikasi = (isi: string) => {
    if (isi && (!isi.endsWith('\\n') || isi.includes('RUSAK'))) throw new Error('Jurnal tidak valid');
  };
  const arsip = buatArsipJurnalAuditNAS(jurnal, new Date('2026-12-13T00:00:00.000Z'));
  assert.equal(arsip.jumlahEntri, 2);
  assert.equal(verifikasiArsipJurnalAuditNAS(JSON.stringify(arsip)).isi, jurnal);

  const rusak = { ...arsip, isi: jurnal.replace('"b"', '"x"') };
  assert.throws(() => verifikasiArsipJurnalAuditNAS(JSON.stringify(rusak)), /Integritas/);

  const pulih = await pulihkanEkorJurnalAuditNAS(jurnal + '{"versi":1', verifikasi);
  assert.equal(pulih.isiPulih, jurnal);
  assert.equal(pulih.fragmenDibuang, true);
  await assert.rejects(() => pulihkanEkorJurnalAuditNAS(jurnal + 'RUSAK\\n', verifikasi));

  let arsipTersimpan = '';
  let jurnalKosong = false;
  const hasil = await rotasiJurnalAuditNAS({
    isiJurnal: jurnal,
    verifikasiJurnal: verifikasi,
    simpanArsipAtomik: async (_nama, isi) => { arsipTersimpan = isi; return arsipTersimpan; },
    kosongkanJurnalAtomik: async () => { jurnalKosong = true; },
    sekarang: () => new Date('2026-12-13T00:00:00.000Z'),
  });
  assert.equal(hasil.diputar, true);
  assert.equal(hasil.jumlahEntri, 2);
  assert.equal(jurnalKosong, true);

  jurnalKosong = false;
  await assert.rejects(() => rotasiJurnalAuditNAS({
    isiJurnal: jurnal,
    verifikasiJurnal: verifikasi,
    simpanArsipAtomik: async () => '{"arsip":"palsu"}',
    kosongkanJurnalAtomik: async () => { jurnalKosong = true; },
  }));
  assert.equal(jurnalKosong, false, 'Jurnal aktif tidak boleh dikosongkan jika arsip gagal diverifikasi.');

  assert.throws(() => buatArsipJurnalAuditNAS(jurnal + 'x'), /baris terakhir/);
  assert.throws(() => buatArsipJurnalAuditNAS(jurnal, new Date(), 1024, 1), /batas/);
  console.log('Fase 346: 10 pemeriksaan rotasi, pemulihan, dan integritas arsip lulus.');
}
void utama();
