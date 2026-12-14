/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 485. */
import assert from 'node:assert/strict';
import { buatPenyimpananOutbox } from '../../src/realtime/websocket/websocketClientOutboxFactory';
import {
  PenyimpananOutboxNativeBridge,
  type JembatanOutboxNative,
} from '../../src/realtime/websocket/websocketClientOutboxNativeBridge';
import type { PesanTertundaWebSocket } from '../../src/realtime/websocket/websocketClientOutbox';

const pesan: PesanTertundaWebSocket = {
  idPesan: 'id-485', identitasPengguna: 'akun-a', acara: 'pesan_baru',
  ruang: 'ruang-1', data: { teks: 'uji' }, dibuatPada: 123, percobaan: 0,
};
const data = new Map<string, PesanTertundaWebSocket>();
const panggilan: string[] = [];
const bridge: JembatanOutboxNative = {
  async panggil<T>(metode: string, args: Record<string, unknown>): Promise<T> {
    panggilan.push(metode);
    if (metode === 'outbox.simpan') {
      const p = args.pesan as PesanTertundaWebSocket;
      data.set(p.identitasPengguna + '|' + p.idPesan, { ...p });
      return { berhasil: true } as T;
    }
    if (metode === 'outbox.daftar') {
      const id = args.identitasPengguna as string;
      return [...data.values()].filter(p => p.identitasPengguna === id) as T;
    }
    if (metode === 'outbox.hapus') {
      const key = args.identitasPengguna + '|' + args.idPesan;
      return { dihapus: data.delete(key) } as T;
    }
    throw new Error('Metode tidak dikenal');
  },
};
for (const platform of ['android', 'desktop'] as const) {
  const storage = new PenyimpananOutboxNativeBridge(platform, bridge);
  await storage.simpan(pesan);
  assert.deepEqual(await storage.daftar('akun-a'), [pesan]);
  assert.deepEqual(await storage.daftar('akun-b'), []);
  assert.equal(await storage.hapus('akun-b', pesan.idPesan), false);
  assert.equal(await storage.hapus('akun-a', pesan.idPesan), true);
  assert.equal((await storage.daftar('akun-a')).length, 0);
}
assert.throws(() => new PenyimpananOutboxNativeBridge('android', {} as JembatanOutboxNative), /jembatan/i);
await assert.rejects(() => new PenyimpananOutboxNativeBridge('desktop', bridge)
  .simpan({ ...pesan, percobaan: -1 }), /tidak valid/i);
assert.throws(() => buatPenyimpananOutbox({ platform: 'android' }), /jembatan native/i);
assert.throws(() => buatPenyimpananOutbox({ platform: 'browser', jembatanNative: bridge }), /tidak menerima/i);
const fakeFactory = { open: () => { throw new Error('factory tidak boleh membuka IndexedDB pada konstruksi'); } } as unknown as IDBFactory;
assert.equal(typeof buatPenyimpananOutbox({ platform: 'browser', indexedDB: fakeFactory }).simpan, 'function');
assert.deepEqual(panggilan, [
  'outbox.simpan','outbox.daftar','outbox.daftar','outbox.hapus','outbox.hapus','outbox.daftar',
  'outbox.simpan','outbox.daftar','outbox.daftar','outbox.hapus','outbox.hapus','outbox.daftar',
]);
console.log('Fase 485: 16 pemeriksaan factory dan bridge outbox lintas platform lulus.');
