import { strict as assert } from 'node:assert';
import {
  buatPencatatPeristiwaKeamanan,
  validasiPeristiwaKeamanan,
  type MasukanPeristiwaKeamanan,
  type PeristiwaKeamananTervalidasi,
} from '../../src/host/keamanan/pencatat-peristiwa-keamanan';

const contoh: MasukanPeristiwaKeamanan = {
  domain: 'jaringan_dns',
  sumber: 'pengaturan_jaringan',
  aksi: 'ubah_dns',
  hasil: 'berhasil',
  waktu: '2026-12-13T10:20:30+07:00',
  ringkasan: 'DNS sistem berhasil diperbarui.',
};

const valid = validasiPeristiwaKeamanan(contoh);
assert.equal(valid.versi, 1);
assert.equal(valid.waktu, '2026-12-13T03:20:30.000Z');
assert.equal(valid.domain, 'jaringan_dns');

const tersensor = validasiPeristiwaKeamanan({
  ...contoh,
  ringkasan: 'Token=rahasia123 dan /etc/nusantara/rahasia.conf diperbarui',
});
assert.ok(!tersensor.ringkasan.includes('rahasia123'));
assert.ok(!tersensor.ringkasan.includes('/etc/nusantara'));

for (const perubahan of [
  { domain: 'kernel' },
  { sumber: '../renderer' },
  { aksi: 'ubah DNS' },
  { hasil: 'sukses' },
  { waktu: '13-12-2026 10:20' },
  { waktu: '2026-02-30T10:20:30Z' },
  { ringkasan: '   ' },
] as Array<Partial<MasukanPeristiwaKeamanan>>) {
  assert.throws(() => validasiPeristiwaKeamanan({ ...contoh, ...perubahan } as MasukanPeristiwaKeamanan));
}

const urutan: string[] = [];
let gagalSekali = true;
const pencatat = buatPencatatPeristiwaKeamanan({
  async tulis(peristiwa: PeristiwaKeamananTervalidasi) {
    urutan.push(peristiwa.aksi);
    if (peristiwa.aksi === 'gagal_simpan' && gagalSekali) {
      gagalSekali = false;
      throw new Error('penyimpanan tidak tersedia');
    }
  },
});
const peristiwaGagal = { ...contoh, aksi: 'gagal_simpan', hasil: 'gagal' as const };
const peristiwaBerikut = { ...contoh, aksi: 'berikutnya' };
const hasil = await Promise.allSettled([
  pencatat.catat(peristiwaGagal),
  pencatat.catat(peristiwaBerikut),
]);
assert.equal(hasil[0].status, 'rejected');
assert.equal(hasil[1].status, 'fulfilled');
assert.deepEqual(urutan, ['gagal_simpan', 'berikutnya']);

assert.throws(() => buatPencatatPeristiwaKeamanan({} as never));
console.log('Fase 429 — kontrak peristiwa keamanan: LULUS (validasi, sanitasi, antrean, dan kegagalan penyimpanan).');
