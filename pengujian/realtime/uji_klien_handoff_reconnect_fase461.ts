/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 461. */
import assert from 'node:assert/strict';
import { PengelolaHandoffReconnectWebSocket } from '../../src/realtime/websocket/websocketHandoffReconnectClient';

const buatKoneksi = (nama: string, log: string[]) => ({
  saatTutup: (_penangan: (kode: number, alasan?: string) => void) => () => {},
  tutup: () => { log.push(`tutup:${nama}`); },
});
const log: string[] = [];
const awal = buatKoneksi('lama', log);
const baru = buatKoneksi('baru', log);
const instruksi = {
  tipe: 'sistem' as const, acara: 'reconnect_diperlukan' as const, versi: 1 as const,
  alasan: 'pemeliharaan', tujuan: { idNode: 'node-b', alamat: 'wss://node-b.example/ws' },
  protokolTiket: 'nusantara-auth' as const, tiket: 'a'.repeat(64), kedaluwarsaPada: 20_000,
};
let sekarang = 10_000;
let panggilan = 0;
const klien = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: awal,
  sekarang: () => sekarang,
  bukaKoneksi: async opsi => {
    panggilan++;
    assert.equal(opsi.alamat, instruksi.tujuan.alamat);
    assert.equal(opsi.subprotokol, `nusantara-auth.${instruksi.tiket}`);
    return baru;
  },
});
assert.deepEqual(await klien.tanganiInstruksi({ ...instruksi, tiket: 'tidak-valid' }), {
  berhasil: false, alasan: 'instruksi_tidak_valid',
});
assert.deepEqual(await klien.tanganiInstruksi({ ...instruksi, kedaluwarsaPada: 9_999 }), {
  berhasil: false, alasan: 'kedaluwarsa',
});
const hasil = await klien.tanganiInstruksi(instruksi);
assert.equal(hasil.berhasil, true);
assert.equal(panggilan, 1);
assert.equal(klien.dapatkanKoneksiAktif(), baru);
assert.equal(klien.dapatkanNodeAktif(), 'node-b');
assert.deepEqual(log, ['tutup:lama'], 'socket lama baru ditutup setelah handoff berhasil');

const gagal = new PengelolaHandoffReconnectWebSocket({
  koneksiAwal: baru,
  sekarang: () => sekarang,
  bukaKoneksi: async () => { throw new Error('jaringan putus'); },
});
const hasilGagal = await gagal.tanganiInstruksi({ ...instruksi, tiket: 'b'.repeat(64) });
assert.deepEqual(hasilGagal, { berhasil: false, alasan: 'gagal_menyambung' });
assert.equal(gagal.dapatkanKoneksiAktif(), baru, 'socket lama harus tetap aktif jika handoff gagal');
assert.equal(gagal.sedangBerpindah(), false);
sekarang = 30_000;
assert.deepEqual(await gagal.tanganiInstruksi(instruksi), { berhasil: false, alasan: 'kedaluwarsa' });
const insecure = await gagal.tanganiInstruksi({ ...instruksi, tujuan: { idNode: 'node-c', alamat: 'ws://node-c.example/ws' } });
assert.deepEqual(insecure, { berhasil: false, alasan: 'instruksi_tidak_valid' });
console.log('Fase 461: 9 pemeriksaan klien handoff reconnect lulus.');
