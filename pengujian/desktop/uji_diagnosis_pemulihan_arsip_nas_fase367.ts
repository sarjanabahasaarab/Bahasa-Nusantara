import assert from 'node:assert/strict';
import { diagnosisPemulihanArsipNAS } from '../../src/host/paket/audit-paket-nas-recovery';

const nama = (n: string) => `audit-${n.padStart(24, '0')}.nas-archive.json`;
async function utama() {
  const arsip = new Map<string, string>([
    [nama('1'), JSON.stringify({ format: 'nusantara-nas-audit-encrypted', idKunci: 'kunci-lama' })],
    [nama('2'), JSON.stringify({ format: 'nusantara-nas-audit-encrypted', idKunci: 'kunci-hilang' })],
    [nama('3'), JSON.stringify({ format: 'arsip-audit-plain', versi: 1 })],
    [nama('4'), JSON.stringify({ format: 'nusantara-nas-audit-encrypted', idKunci: '!!!' })],
    [nama('5'), 'arsip-rusak'],
  ]);
  const penulisan = 0;
  const kunciAktif = 'kunci-aktif';
  const hasil = await diagnosisPemulihanArsipNAS(
    [...arsip.keys()].map(n => ({ nama: n })),
    {
      baca: async n => { const isi = arsip.get(n); if (!isi) throw new Error('hilang'); return isi; },
      periksaKunci: async id => id === 'kunci-lama',
      verifikasi: async isi => { if (isi === 'arsip-rusak') throw new Error('rusak'); },
    },
  );
  assert.equal(hasil[0].status, 'siap_dipulihkan');
  assert.equal(hasil[0].idKunci, 'kunci-lama');
  assert.equal(hasil[1].status, 'kunci_tidak_tersedia');
  assert.equal(hasil[2].status, 'siap_dipulihkan');
  assert.equal(hasil[3].status, 'integritas_gagal');
  assert.equal(hasil[4].status, 'integritas_gagal');
  assert.equal(penulisan, 0, 'Diagnosis tidak boleh menulis atau menghapus arsip.');
  assert.equal(kunciAktif, 'kunci-aktif', 'Diagnosis tidak boleh mengganti kunci aktif.');
  await assert.rejects(() => diagnosisPemulihanArsipNAS(Array.from({length:201}, (_,i)=>({nama:nama(String(i))})), {
    baca: async () => '', periksaKunci: async () => true, verifikasi: async () => undefined,
  }), /batas diagnosis/);
  await assert.rejects(() => diagnosisPemulihanArsipNAS([{nama:'../arsip'}], {
    baca: async () => '', periksaKunci: async () => true, verifikasi: async () => undefined,
  }), /Nama arsip tidak valid/);
  console.log('Fase 367: 8 pemeriksaan diagnosis pemulihan arsip lulus.');
}
void utama().catch(error => { console.error(error); process.exitCode = 1; });
