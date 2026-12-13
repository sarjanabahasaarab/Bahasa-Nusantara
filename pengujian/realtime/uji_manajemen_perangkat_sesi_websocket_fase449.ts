/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 449 — manajemen perangkat dan sesi lintas perangkat.
 */
import assert from 'node:assert/strict';
import {
  PengelolaPerangkatSesiWebSocket,
  PenyimpanPerangkatSesiMemori,
  PenyimpanPerangkatSesiRedis,
  type KlienRedisPerangkatSesiWebSocket,
  type PerangkatSesiWebSocket,
} from '../../src/realtime/websocket/websocketDeviceSessionManager';

const sesiA = { idPengguna: 'pengguna-1', idSesi: 'sesi-a' };
let waktu = 1_800_000_000_000;
const perangkat = (idPerangkat: string, idSesi: string, terakhirAktifPada = waktu): PerangkatSesiWebSocket => ({
  idPerangkat, idSesi, idPengguna: 'pengguna-1', namaPerangkat: idPerangkat,
  platform: 'android', dibuatPada: terakhirAktifPada, terakhirAktifPada,
  kedaluwarsaPada: terakhirAktifPada + 60_000,
});
class RedisPalsu implements KlienRedisPerangkatSesiWebSocket {
  readonly hash = new Map<string, string>();
  async eval(script: string, opsi: { keys: string[]; arguments: string[] }): Promise<unknown> {
    if (script.includes('NUSANTARA_WS_DEVICE_UPSERT_V1')) { this.hash.set(opsi.arguments[0], opsi.arguments[1]); return 1; }
    if (script.includes('NUSANTARA_WS_DEVICE_LIST_V1')) return [...this.hash.values()];
    if (script.includes('NUSANTARA_WS_DEVICE_DELETE_V1')) return this.hash.delete(opsi.arguments[0]) ? 1 : 0;
    throw new Error('Skrip Redis perangkat tidak dikenal');
  }
}
let jumlah = 0;
async function uji(nama: string, fn: () => Promise<void>) {
  await fn(); jumlah++; console.log(`[LULUS] ${nama}`);
}

await uji('perangkat didaftarkan dari identitas sesi terverifikasi dan waktu server', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => {}, sekarang: () => waktu });
  const hasil = await manager.daftarkan(sesiA, { idPerangkat: 'dev-a', namaPerangkat: 'Ponsel Utama', platform: 'android', versiAplikasi: '1.0.0' });
  assert.equal(hasil.idPengguna, 'pengguna-1');
  assert.equal(hasil.idSesi, 'sesi-a');
  assert.equal(hasil.terakhirAktifPada, waktu);
  assert.equal((await manager.daftarPerangkat(sesiA)).length, 1);
});

await uji('daftar perangkat hanya menampilkan perangkat milik pengguna dan lease aktif', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  await store.simpan(perangkat('dev-a', 'sesi-a'));
  await store.simpan({ ...perangkat('dev-expired', 'sesi-x', waktu - 120_000), kedaluwarsaPada: waktu });
  await store.simpan({ ...perangkat('dev-b', 'sesi-b'), idPengguna: 'pengguna-lain' });
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => {}, sekarang: () => waktu });
  const hasil = await manager.daftarPerangkat(sesiA);
  assert.deepEqual(hasil.map(x => x.idPerangkat), ['dev-a']);
});

await uji('pencabutan perangkat memanggil sumber autentikasi lalu memutus koneksi', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  await store.simpan(perangkat('dev-a', 'sesi-a'));
  await store.simpan(perangkat('dev-a', 'sesi-a-lain'));
  const urutan: string[] = [];
  const manager = new PengelolaPerangkatSesiWebSocket({
    penyimpan: store, cabutSesi: async id => { urutan.push('cabut:' + id); },
    putusSesi: async id => { urutan.push('putus:' + id); return 1; }, sekarang: () => waktu,
  });
  const hasil = await manager.cabutPerangkat(sesiA, 'dev-a');
  assert.deepEqual(urutan, ['cabut:sesi-a', 'putus:sesi-a', 'cabut:sesi-a-lain', 'putus:sesi-a-lain']);
  assert.deepEqual(hasil, { dicabut: 2, gagal: 0 });
  assert.equal((await store.daftar('pengguna-1')).length, 0);
});

await uji('kegagalan pencabutan tidak menghapus catatan atau mengaku sukses', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  await store.simpan(perangkat('dev-a', 'sesi-a'));
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => { throw new Error('auth down'); }, sekarang: () => waktu });
  const hasil = await manager.cabutPerangkat(sesiA, 'dev-a');
  assert.deepEqual(hasil, { dicabut: 0, gagal: 1 });
  assert.equal((await store.daftar('pengguna-1')).length, 1);
});

await uji('cabut semua perangkat mempertahankan sesi saat ini bila diminta', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  await store.simpan(perangkat('dev-current', 'sesi-a'));
  await store.simpan(perangkat('dev-other', 'sesi-b'));
  await store.simpan(perangkat('dev-third', 'sesi-c'));
  const revoked: string[] = [];
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async id => { revoked.push(id); }, sekarang: () => waktu });
  const hasil = await manager.cabutSemuaPerangkat(sesiA, true);
  assert.deepEqual(revoked, ['sesi-b', 'sesi-c']);
  assert.deepEqual(hasil, { dicabut: 2, gagal: 0 });
  assert.deepEqual((await store.daftar('pengguna-1')).map(x => x.idSesi), ['sesi-a']);
});

await uji('pengguna tidak dapat mencabut perangkat milik pengguna lain', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  await store.simpan({ ...perangkat('dev-foreign', 'sesi-foreign'), idPengguna: 'pengguna-lain' });
  let dipanggil = false;
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => { dipanggil = true; }, sekarang: () => waktu });
  const hasil = await manager.cabutPerangkat(sesiA, 'dev-foreign');
  assert.deepEqual(hasil, { dicabut: 0, gagal: 0 });
  assert.equal(dipanggil, false);
});

await uji('adapter Redis menyimpan, membaca, dan menghapus rekaman perangkat', async () => {
  const redis = new RedisPalsu();
  const store = new PenyimpanPerangkatSesiRedis(redis);
  await store.simpan(perangkat('dev-a', 'sesi-a'));
  await store.simpan({ ...perangkat('dev-b', 'sesi-b'), idPengguna: 'pengguna-lain' });
  assert.equal((await store.daftar('pengguna-1')).length, 1);
  assert.equal(await store.hapus('dev-a', 'sesi-a'), true);
  assert.equal(await store.hapus('dev-a', 'sesi-a'), false);
});

await uji('input metadata dan masa berlaku tidak valid ditolak', async () => {
  const store = new PenyimpanPerangkatSesiMemori();
  const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => {}, sekarang: () => waktu });
  await assert.rejects(() => manager.daftarkan(sesiA, { idPerangkat: 'dev:bad', namaPerangkat: 'Ponsel', platform: 'android' }), /ID perangkat/);
  await assert.rejects(() => manager.daftarkan(sesiA, { idPerangkat: 'dev-a', namaPerangkat: 'Ponsel', platform: 'toaster' as any }), /Platform/);
  assert.throws(() => new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async () => {}, masaBerlakuMs: 1 }), /Masa berlaku/);
});

console.log(`Fase 449: ${jumlah}/8 pengujian lulus.`);
