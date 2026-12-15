/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 462. */
import assert from 'node:assert/strict';
import { PengelolaHandoffReconnectWebSocket } from '../../src/realtime/websocket/websocketHandoffReconnectClient';

const buatKoneksi = (nama: string, log: string[]) => ({
  saatTutup: (_penangan: (kode: number, alasan?: string) => void) => () => {},
  tutup: () => { log.push(`tutup:${nama}`); },
});
const instruksi = {
  tipe: 'sistem' as const, acara: 'reconnect_diperlukan' as const, versi: 1 as const,
  alasan: 'pemeliharaan', tujuan: { idNode: 'node-b', alamat: 'wss://node-b.example/ws' },
  protokolTiket: 'nusantara-auth' as const, tiket: 'c'.repeat(64), kedaluwarsaPada: 50_000,
};
const log: string[] = [];
const lama = buatKoneksi('lama', log);
const baru = buatKoneksi('baru', log);
let konteksDiterima: unknown;
let sinkronSelesai = false;
const klien = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: lama,
  sekarang: () => 10_000,
  bukaKoneksi: async () => baru,
  ambilKonteks: () => ({ ruang: ['kelas-7', 'projek:os', 'kelas-7'], urutanTerakhirDiakui: 42 }),
  pulihkanKonteks: async (koneksi, konteks) => {
    assert.equal(koneksi, baru);
    konteksDiterima = konteks;
    assert.deepEqual(log, [], 'socket lama belum boleh ditutup sebelum sinkronisasi');
    sinkronSelesai = true;
    return true;
  },
});
const hasil = await klien.tanganiInstruksi(instruksi);
assert.deepEqual(hasil, { berhasil: true, idNode: 'node-b', alamat: 'wss://node-b.example/ws' });
assert.deepEqual(konteksDiterima, { ruang: ['kelas-7', 'projek:os'], urutanTerakhirDiakui: 42 });
assert.equal(sinkronSelesai, true);
assert.deepEqual(log, ['tutup:lama']);

const logGagal: string[] = [];
const lamaGagal = buatKoneksi('lama-gagal', logGagal);
const baruGagal = buatKoneksi('baru-gagal', logGagal);
const gagal = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: lamaGagal,
  bukaKoneksi: async () => baruGagal,
  ambilKonteks: () => ({ ruang: ['rahasia'], urutanTerakhirDiakui: 7 }),
  pulihkanKonteks: async () => false,
});
assert.deepEqual(await gagal.tanganiInstruksi(instruksi), { berhasil: false, alasan: 'gagal_sinkronisasi' });
assert.deepEqual(logGagal, ['tutup:baru-gagal'], 'koneksi baru ditutup, koneksi lama dipertahankan');
assert.equal(gagal.dapatkanKoneksiAktif(), lamaGagal);

const logTimeout: string[] = [];
const lamaTimeout = buatKoneksi('lama-timeout', logTimeout);
const baruTimeout = buatKoneksi('baru-timeout', logTimeout);
const timeout = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: lamaTimeout,
  bukaKoneksi: async () => baruTimeout,
  ambilKonteks: () => ({ ruang: [], urutanTerakhirDiakui: 0 }),
  pulihkanKonteks: () => new Promise<boolean>(() => {}),
  batasWaktuSinkronisasiMs: 100,
});
assert.deepEqual(await timeout.tanganiInstruksi(instruksi), { berhasil: false, alasan: 'waktu_sinkronisasi_habis' });
assert.deepEqual(logTimeout, ['tutup:baru-timeout']);
assert.equal(timeout.dapatkanKoneksiAktif(), lamaTimeout);

assert.throws(() => new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: lama, bukaKoneksi: async () => baru, ambilKonteks: () => ({ ruang: [], urutanTerakhirDiakui: 0 }),
}), /wajib tersedia/, 'callback pemulihan harus dipasangkan');
const konteksTidakValid = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: lama, bukaKoneksi: async () => baru,
  ambilKonteks: () => ({ ruang: Array.from({ length: 101 }, (_, i) => `ruang-${i}`), urutanTerakhirDiakui: 0 }),
  pulihkanKonteks: async () => true,
});
assert.deepEqual(await konteksTidakValid.tanganiInstruksi(instruksi), { berhasil: false, alasan: 'gagal_sinkronisasi' });
assert.equal(konteksTidakValid.dapatkanKoneksiAktif(), lama);
console.log('Fase 462: 12 pemeriksaan sinkronisasi handoff lulus.');
