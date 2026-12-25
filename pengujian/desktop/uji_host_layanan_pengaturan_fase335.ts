import { strict as assert } from 'node:assert';
import {
  buatHostPengaturan,
  HostLayananPengaturan,
  type BackendPengaturanNative,
} from '../../src/host/pengaturan/host-layanan-pengaturan';
import type { NilaiPengaturan, PengaturanKunci } from '../../src/desktop/settings/layanan-pengaturan';

const tanpaBackend = buatHostPengaturan();
assert.equal(tanpaBackend.versiApi, 1);
assert.deepEqual(await tanpaBackend.pengaturan.bacaKapabilitas(), {});
assert.equal((await tanpaBackend.pengaturan.terapkan('wifi', true)).berhasil, false);
tanpaBackend.pengaturan.tutup();

const nilai = new Map<PengaturanKunci, NilaiPengaturan>([['wifi', false], ['volume', 40]]);
let kirimPerubahan: ((kunci: PengaturanKunci, nilai: NilaiPengaturan) => void) | undefined;
const backend: BackendPengaturanNative = {
  async kapabilitas() {
    return { wifi: true, volume: true, bluetooth: 'aktif' } as never;
  },
  async baca(kunci) {
    const value = nilai.get(kunci);
    return value === undefined
      ? { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Belum ada nilai.' }
      : { berhasil: true, nilai: value };
  },
  async terapkan(kunci, value) {
    nilai.set(kunci, value);
    return { berhasil: true, nilai: value };
  },
  berlangganan(pendengar) {
    kirimPerubahan = pendengar;
    return () => { kirimPerubahan = undefined; };
  },
};

const izinDitolak = new HostLayananPengaturan(backend, () => false);
assert.deepEqual(await izinDitolak.bacaKapabilitas(), { wifi: true, volume: true });
assert.equal((await izinDitolak.baca('wifi')).berhasil, false);
assert.equal((await izinDitolak.terapkan('wifi', true)).berhasil, false);
izinDitolak.tutup();

const host = new HostLayananPengaturan(backend, (kunci) => kunci === 'wifi');
assert.deepEqual(await host.baca('wifi'), { berhasil: true, nilai: false });
assert.deepEqual(await host.terapkan('wifi', true), { berhasil: true, nilai: true });
assert.equal((await host.terapkan('volume', 101)).berhasil, false);
assert.equal((await host.terapkan('kecerahan', 44.5)).berhasil, false, 'Host harus menolak kecerahan pecahan.');
assert.equal((await host.terapkan('bluetooth', true)).berhasil, false, 'Izin perubahan Bluetooth harus ditolak.');
assert.equal((await host.terapkan('wifi' as PengaturanKunci, 'aktif' as NilaiPengaturan)).berhasil, false);

let jumlahPeristiwa = 0;
const stop = host.berlangganan(() => { jumlahPeristiwa += 1; });
kirimPerubahan?.('wifi', false);
kirimPerubahan?.('bluetooth', true);
await new Promise(resolve => setTimeout(resolve, 0));
assert.equal(jumlahPeristiwa, 1, 'Peristiwa hanya diteruskan setelah izin baca lolos.');
stop();
assert.equal(jumlahPeristiwa, 1);
host.tutup();
assert.equal(kirimPerubahan, undefined);

const backendRusak: BackendPengaturanNative = {
  async kapabilitas() { throw new Error('gagal'); },
  async baca() { throw new Error('gagal'); },
  async terapkan() { throw new Error('gagal'); },
};
const hostRusak = new HostLayananPengaturan(backendRusak, () => true);
assert.deepEqual(await hostRusak.bacaKapabilitas(), {});
assert.equal((await hostRusak.baca('wifi')).berhasil, false);
hostRusak.tutup();

console.log('Fase 335 — host layanan Pengaturan: LULUS (14 pemeriksaan)');
