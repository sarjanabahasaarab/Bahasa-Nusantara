import { strict as assert } from 'node:assert';
import {
  buatAdapterPengaturanNative,
  type HostNusantaraNative,
} from '../../src/desktop/settings/adapter-pengaturan-native';
import { LayananPengaturanDesktop } from '../../src/desktop/settings/layanan-pengaturan';

assert.equal(buatAdapterPengaturanNative(undefined), undefined, 'Browser biasa tidak boleh membuat adapter palsu.');

let perubahan: ((data: unknown) => void) | undefined;
const nilai = new Map<string, boolean | number | string>([['wifi', false], ['volume', 35], ['mute', false], ['mute-mikrofon', false], ['kecerahan', 72]]);
const host: HostNusantaraNative = {
  versiApi: 1,
  pengaturan: {
    async bacaKapabilitas() {
      return { wifi: true, volume: true, mute: true, 'mute-mikrofon': true, kecerahan: true, bluetooth: 'ya', fiturAsing: true };
    },
    async baca(kunci) {
      const value = nilai.get(kunci);
      return value === undefined
        ? { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Belum didukung' }
        : { berhasil: true, nilai: value };
    },
    async terapkan(kunci, value) {
      nilai.set(kunci, value);
      return { berhasil: true, nilai: value };
    },
    berlangganan(pendengar) {
      perubahan = pendengar;
      return () => { perubahan = undefined; };
    },
  },
};

const adapter = buatAdapterPengaturanNative(host);
assert.ok(adapter);
const layanan = new LayananPengaturanDesktop(adapter);
assert.deepEqual(await layanan.kapabilitas(), { wifi: true, volume: true, mute: true, 'mute-mikrofon': true, kecerahan: true }, 'Kapabilitas asing atau bertipe salah harus dibuang.');
assert.deepEqual(await layanan.baca('wifi'), { berhasil: true, nilai: false });
assert.deepEqual(await layanan.terapkan('wifi', true), { berhasil: true, nilai: true });
assert.deepEqual(await layanan.baca('wifi'), { berhasil: true, nilai: true });
assert.equal((await layanan.terapkan('volume', 150)).berhasil, false, 'Nilai di luar batas harus ditolak.');
assert.deepEqual(await layanan.baca('mute'), { berhasil: true, nilai: false });
assert.deepEqual(await layanan.terapkan('mute', true), { berhasil: true, nilai: true });
assert.deepEqual(await layanan.baca('mute-mikrofon'), { berhasil: true, nilai: false });
assert.deepEqual(await layanan.terapkan('mute-mikrofon', true), { berhasil: true, nilai: true });
assert.deepEqual(await layanan.baca('kecerahan'), { berhasil: true, nilai: 72 });
assert.deepEqual(await layanan.terapkan('kecerahan', 48), { berhasil: true, nilai: 48 });
assert.equal((await layanan.terapkan('kecerahan', 101)).berhasil, false, 'Kecerahan di luar batas harus ditolak.');

let eventCount = 0;
const stop = layanan.berlangganan(() => { eventCount += 1; });
perubahan?.({ kunci: 'wifi', nilai: false });
perubahan?.({ kunci: 'wifi', nilai: 'on' });
perubahan?.({ kunci: 'fiturAsing', nilai: true });
perubahan?.({ kunci: 'mute', nilai: true });
perubahan?.({ kunci: 'mute-mikrofon', nilai: true });
assert.equal(eventCount, 3, 'Hanya peristiwa yang valid boleh diteruskan.');
stop();
assert.equal(perubahan, undefined);

const versiTidakCocok = buatAdapterPengaturanNative({ ...host, versiApi: 2 } as unknown as HostNusantaraNative);
assert.equal(versiTidakCocok, undefined, 'Versi API yang tidak dikenal harus ditolak.');

const hostRusak = buatAdapterPengaturanNative({
  versiApi: 1,
  pengaturan: {
    bacaKapabilitas: undefined as never,
    baca: undefined as never,
    terapkan: undefined as never,
  },
});
assert.equal(hostRusak, undefined, 'Host dengan API tidak lengkap harus ditolak.');

console.log('Fase 334 — adapter jembatan pengaturan native: LULUS (11 pemeriksaan)');
