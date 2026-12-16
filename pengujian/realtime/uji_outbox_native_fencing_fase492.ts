/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 492. */
import assert from 'node:assert/strict';
import type { DataOutboxNativeSesi, KonteksSesiOutboxNative } from '../../src/realtime/websocket/websocketClientOutboxNativeSession';
import type { PengikatSesiOutboxNative, JembatanOutboxNativeDenganFencing } from '../../src/realtime/websocket/websocketClientOutboxNativeFencing';
import { PenyimpananOutboxNativeDenganFencing } from '../../src/realtime/websocket/websocketClientOutboxNativeFencing';
import type { PesanTertundaWebSocket } from '../../src/realtime/websocket/websocketClientOutbox';

let sesi: KonteksSesiOutboxNative | null = { identitasPengguna: 'akun-a', idSesi: 'sesi-a', generasi: 1 };
const data = new Map<string, DataOutboxNativeSesi>();
let gantiSaatBaca = false;
const cocok = (p: PengikatSesiOutboxNative) => !!sesi && p.idSesi === sesi.idSesi && p.generasi === sesi.generasi;
const host: JembatanOutboxNativeDenganFencing = {
  async konteksSesiAktif() {
    const hasil = sesi ? { ...sesi } : null;
    if (gantiSaatBaca) { gantiSaatBaca = false; sesi = { identitasPengguna: 'akun-b', idSesi: 'sesi-b', generasi: 2 }; }
    return hasil;
  },
  async simpanDalamSesi(p, pesan) {
    if (!cocok(p)) return { berhasil: false };
    data.set(pesan.idPesan, { ...pesan }); return { berhasil: true };
  },
  async daftarDalamSesi(p) { return cocok(p) ? [...data.values()] : []; },
  async hapusDalamSesi(p, idPesan) { return cocok(p) ? { dihapus: data.delete(idPesan) } : { dihapus: false }; },
};
const store = new PenyimpananOutboxNativeDenganFencing(host);
const pesan: PesanTertundaWebSocket = { idPesan: 'm-1', identitasPengguna: 'akun-a', acara: 'pesan_baru', ruang: 'uji', data: { isi: 'aman' }, dibuatPada: 1, percobaan: 0 };

await store.simpan(pesan);
assert.equal((await store.daftar('akun-a')).length, 1);
assert.equal(await store.hapus('akun-a', 'm-1'), true);
await assert.rejects(() => store.daftar('akun-b'), /tidak cocok/i);
gantiSaatBaca = true;
await assert.rejects(() => store.simpan({ ...pesan, idPesan: 'm-race' }), /generasi sesi telah berubah/i);
assert.equal(data.has('m-race'), false, 'operasi dari sesi lama tidak boleh masuk ke akun baru');
await assert.rejects(() => store.daftar('akun-a'), /tidak cocok/i);
sesi = null;
await assert.rejects(() => store.daftar('akun-b'), /sesi autentikasi native/i);
assert.throws(() => new PenyimpananOutboxNativeDenganFencing({} as never), /fencing lengkap/i);
console.log('Fase 492: 9 pemeriksaan fencing sesi native lulus.');
