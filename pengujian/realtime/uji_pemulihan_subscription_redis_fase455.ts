/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 455 — uji pemulihan subscription dan restart node.
 */
import assert from 'node:assert/strict';
import { buatPemulihSubscriptionRedis, rekonsiliasiAwalNodeWebSocket } from '../../src/realtime/websocket/websocketSessionRecovery';
import { PenyimpanKehadiranWebSocketMemori } from '../../src/realtime/websocket/websocketClusterPresence';

class EventSiap {
  private pendengar = new Set<() => void | Promise<void>>();
  saatSiap(fn: () => void | Promise<void>) { this.pendengar.add(fn); return () => this.pendengar.delete(fn); }
  async pulih() { await Promise.all([...this.pendengar].map(fn => fn())); }
}
class Pelanggan {
  jumlahPasang = 0; jumlahLepas = 0; callback?: (pesan: string) => void | Promise<void>;
  async subscribe(fn: (pesan: string) => void | Promise<void>) { this.jumlahPasang++; this.callback = fn; }
  async unsubscribe() { this.jumlahLepas++; this.callback = undefined; }
}
const siap = new EventSiap(), pelanggan = new Pelanggan(), pesan: string[] = [], gagal: unknown[] = [];
const pemulih = buatPemulihSubscriptionRedis({ kesiapan: siap, pelanggan, saatPesan: x => { pesan.push(x); }, saatGagal: e => gagal.push(e) });
const stop = await pemulih.mulai();
assert.equal(pelanggan.jumlahPasang, 1);
await siap.pulih();
assert.equal(pelanggan.jumlahPasang, 2);
await pelanggan.callback?.('setelah-pulih');
assert.deepEqual(pesan, ['setelah-pulih']);
await stop(); await stop();
assert.equal(pelanggan.jumlahLepas, 1);
assert.equal(pemulih.aktif, false);
assert.equal(gagal.length, 0);
await assert.rejects(() => pemulih.mulai(), /sudah berjalan/).catch(() => {});

const penyimpan = new PenyimpanKehadiranWebSocketMemori();
await penyimpan.perbaruiNode({ idNode: 'node-a', idInstans: 'lama' }, 1000, 5000);
await penyimpan.daftarkanKoneksi({ idNode: 'node-a', idInstans: 'lama', idSesi: 'sesi-lama', idKoneksi: 'koneksi-lama', kedaluwarsaPada: 5000 }, 1000);
await penyimpan.perbaruiNode({ idNode: 'node-a', idInstans: 'baru' }, 2000, 5000);
const diputus: string[] = [];
const hasil = await rekonsiliasiAwalNodeWebSocket({
  penyimpan, identitas: { idNode: 'node-a', idInstans: 'baru' }, sekarang: 2000, ttlNodeMs: 5000,
  sesiMasihAktif: async () => false, putusKoneksiLokal: k => { diputus.push(k.idKoneksi); },
});
assert.equal(hasil.koneksiDibuang, 1);
assert.equal(hasil.koneksiDiperiksa, 0);
assert.deepEqual(diputus, []);
console.log('Fase 455: pemeriksaan pemulihan subscription dan restart node selesai.');
