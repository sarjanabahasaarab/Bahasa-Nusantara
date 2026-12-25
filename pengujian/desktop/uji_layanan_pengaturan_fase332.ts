// Kontrak Phase 332 dipanggil oleh alias npm test:desktop-settings-service-v332.
import { strict as assert } from 'node:assert';
import {
  LayananPengaturanDesktop,
  type KapabilitasPengaturan,
  type NilaiPengaturan,
  type PengaturanAdapter,
  type PengaturanKunci,
  type StatusLayanan,
} from '../../src/desktop/settings/layanan-pengaturan';

class AdapterUji implements PengaturanAdapter {
  nilai = new Map<PengaturanKunci, NilaiPengaturan>([['wifi', false], ['volume', 50]]);
  kapabilitas: KapabilitasPengaturan = { wifi: true, volume: true };
  async bacaKapabilitas() { return this.kapabilitas; }
  async baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>> {
    const nilai = this.nilai.get(kunci);
    return nilai === undefined
      ? { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Nilai tidak ada.' }
      : { berhasil: true, nilai };
  }
  async terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>> {
    this.nilai.set(kunci, nilai);
    return { berhasil: true, nilai };
  }
}

const tanpaNative = new LayananPengaturanDesktop();
const tidakDidukung = await tanpaNative.terapkan('wifi', true);
assert.equal(tidakDidukung.berhasil, false);
if (!tidakDidukung.berhasil) assert.equal(tidakDidukung.kode, 'TIDAK_DIDUKUNG');

const adapter = new AdapterUji();
const layanan = new LayananPengaturanDesktop(adapter);
assert.deepEqual(await layanan.kapabilitas(), { wifi: true, volume: true });
assert.deepEqual(await layanan.baca('wifi'), { berhasil: true, nilai: false });
assert.deepEqual(await layanan.terapkan('wifi', true), { berhasil: true, nilai: true });
assert.deepEqual(await layanan.baca('wifi'), { berhasil: true, nilai: true });

const volumeTidakValid = await layanan.terapkan('volume', 120);
assert.equal(volumeTidakValid.berhasil, false);
if (!volumeTidakValid.berhasil) assert.equal(volumeTidakValid.kode, 'NILAI_TIDAK_VALID');

const fiturBelumDidukung = await layanan.terapkan('bluetooth', true);
assert.equal(fiturBelumDidukung.berhasil, false);
if (!fiturBelumDidukung.berhasil) assert.equal(fiturBelumDidukung.kode, 'TIDAK_DIDUKUNG');

const kecerahanPecahan = await layanan.terapkan('kecerahan', 50.5);
assert.equal(kecerahanPecahan.berhasil, false, 'Kecerahan pecahan harus ditolak karena backend menerapkan persen integer.');
const skalaTidakValid = await layanan.terapkan('skala-tampilan', '300%');
assert.equal(skalaTidakValid.berhasil, false);
console.log('Fase 332 — kontrak layanan pengaturan native: LULUS (8 pemeriksaan)');
