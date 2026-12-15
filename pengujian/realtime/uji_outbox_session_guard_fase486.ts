/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 486. */
import assert from 'node:assert/strict';
import type {
  PesanTertundaWebSocket,
  PenyimpananPesanTertundaWebSocket,
} from '../../src/realtime/websocket/websocketClientOutbox';
import { PenyimpananOutboxTerikatSesi } from '../../src/realtime/websocket/websocketClientOutboxSessionGuard';

const pesan: PesanTertundaWebSocket = {
  idPesan: 'fase486-1', identitasPengguna: 'akun-a', acara: 'pesan_baru',
  ruang: 'ruang-uji', data: { isi: 'uji' }, dibuatPada: 100, percobaan: 0,
};
const data = new Map<string, PesanTertundaWebSocket>();
const dasar: PenyimpananPesanTertundaWebSocket = {
  async simpan(p) { data.set(p.identitasPengguna + '|' + p.idPesan, { ...p }); },
  async daftar(id) { return [...data.values()].filter(p => p.identitasPengguna === id); },
  async hapus(id, messageId) { return data.delete(id + '|' + messageId); },
};
let sesi: string | null = 'akun-a';
const aman = new PenyimpananOutboxTerikatSesi(dasar, () => sesi);

await aman.simpan(pesan);
assert.deepEqual(await aman.daftar('akun-a'), [pesan]);
assert.equal(await aman.hapus('akun-a', pesan.idPesan), true);

await assert.rejects(() => aman.daftar('akun-b'), /tidak sesuai/i);
await assert.rejects(() => aman.simpan({ ...pesan, identitasPengguna: 'akun-b' }), /tidak sesuai/i);
await assert.rejects(() => aman.hapus('akun-b', 'fase486-1'), /tidak sesuai/i);

sesi = null;
await assert.rejects(() => aman.daftar('akun-a'), /sesi autentikasi tidak tersedia/i);
sesi = 'akun-b';
await assert.rejects(() => aman.daftar('akun-a'), /tidak sesuai/i);
assert.deepEqual(await aman.daftar('akun-b'), []);
assert.throws(() => new PenyimpananOutboxTerikatSesi(dasar, null as never), /penyedia identitas/i);
console.log('Fase 486: 9 pemeriksaan isolasi sesi outbox lulus.');
