/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 460. */
import assert from 'node:assert/strict';
import { KoordinatorDrainReconnectWebSocket } from '../../src/realtime/websocket/websocketDrainReconnectCoordinator';

let drain = false;
let now = 50_000;
let aktif = 2;
let nomorTiket = 0;
let otomatisKosong = true;
const pesan: string[] = [];
const koneksi = [
  { profil: { idPengguna: 'user-a', peran: 'pengguna', metadata: { idSesi: 'sesi-a' } }, kirim: (data: string) => pesan.push(data) },
  { profil: { idPengguna: 'user-b', peran: 'pengguna', metadata: { idSesi: 'sesi-b' } }, kirim: (data: string) => pesan.push(data) },
  { profil: { idPengguna: 'user-c', peran: 'pengguna', metadata: {} }, kirim: (data: string) => pesan.push(data) },
];
const koordinator = new KoordinatorDrainReconnectWebSocket({
  gateway: {
    aturDrainOperator: async value => { drain = value; },
    pilihTujuanKoneksiBaru: async () => {
      assert.equal(drain, true, 'admission harus ditutup sebelum target dipilih');
      return { idNode: 'node-b', alamat: 'wss://node-b.example/ws' };
    },
  },
  tiket: { terbitkan: async klaim => ({
    tiket: (++nomorTiket).toString(16).padStart(64, '0'),
    kedaluwarsaPada: now + (klaim.masaBerlakuMs ?? 30_000),
  }) },
  daftarKoneksi: () => koneksi,
  jumlahKoneksi: () => aktif,
  sekarang: () => now,
  tidur: async ms => { now += ms; if (otomatisKosong) aktif = 0; },
});
const hasil = await koordinator.mulaiDrain('pembaruan sistem');
assert.equal(drain, true);
assert.equal(hasil.diperintahkanReconnect, 2);
assert.equal(hasil.dilewati, 1);
assert.equal(hasil.gagal, 0);
assert.equal(pesan.length, 2);
const instruksi = JSON.parse(pesan[0]);
assert.equal(instruksi.acara, 'reconnect_diperlukan');
assert.equal(instruksi.tujuan.idNode, 'node-b');
assert.equal(instruksi.protokolTiket, 'nusantara-auth');
assert.equal(instruksi.tiket.length, 64);
assert.deepEqual(await koordinator.tungguKoneksiKosong({ batasWaktuMs: 1000 }), {
  selesai: true, koneksiTersisa: 0, waktuTungguMs: 250,
});
aktif = 3;
otomatisKosong = false;
const timeout = await koordinator.tungguKoneksiKosong({ batasWaktuMs: 100, intervalPeriksaMs: 50 });
assert.equal(timeout.selesai, false);
assert.equal(timeout.koneksiTersisa, 3);
assert.equal(drain, true, 'timeout tidak boleh membuka admission otomatis');
await koordinator.bukaPenerimaan();
assert.equal(drain, false);
console.log('Fase 460: 10 pemeriksaan koordinasi drain/reconnect lulus.');
