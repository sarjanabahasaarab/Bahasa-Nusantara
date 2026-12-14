/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 482. */
import assert from 'node:assert/strict';
import { PenyimpananOutboxIndexedDB } from '../../src/realtime/websocket/websocketClientOutboxIndexedDB';
import type { PesanTertundaWebSocket } from '../../src/realtime/websocket/websocketClientOutbox';

// Uji kontrak dan validasi tanpa bergantung pada DOM atau server browser.
assert.throws(() => new PenyimpananOutboxIndexedDB({ indexedDB: undefined as never }), /IndexedDB tidak tersedia/);
assert.throws(() => new PenyimpananOutboxIndexedDB({
  indexedDB: { open: () => { throw new Error('tidak dipakai'); } } as unknown as IDBFactory,
  versi: 0,
}), /konfigurasi/i);

const pesan: PesanTertundaWebSocket = {
  idPesan: 'id-482', identitasPengguna: 'akun-a', acara: 'pesan_baru',
  ruang: 'ruang-1', data: { teks: 'persisten' }, dibuatPada: 100, percobaan: 0,
};
const factory = { open: () => { throw new Error('open tidak semestinya dipanggil pada validasi'); } } as unknown as IDBFactory;
const penyimpanan = new PenyimpananOutboxIndexedDB({ indexedDB: factory });
await assert.rejects(() => penyimpanan.simpan({ ...pesan, percobaan: -1 }), /kolom pesan/i);
await assert.rejects(() => penyimpanan.daftar('  '), /identitas/i);
assert.equal(typeof penyimpanan.tutup, 'function');
console.log('Fase 482: 5 pemeriksaan validasi dan kontrak adaptor IndexedDB lulus.');
