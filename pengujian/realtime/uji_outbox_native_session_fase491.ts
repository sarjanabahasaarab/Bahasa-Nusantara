/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 491. */
import assert from 'node:assert/strict';
import type { DataOutboxNativeSesi, JembatanOutboxNativeTerikatSesi, KonteksSesiOutboxNative } from '../../src/realtime/websocket/websocketClientOutboxNativeSession';
import { PenyimpananOutboxNativeTerikatSesi } from '../../src/realtime/websocket/websocketClientOutboxNativeSession';
import type { PesanTertundaWebSocket } from '../../src/realtime/websocket/websocketClientOutbox';

let konteks: KonteksSesiOutboxNative | null = {
  identitasPengguna: 'akun-a', idSesi: 'sesi-a', generasi: 1,
};
const data = new Map<string, DataOutboxNativeSesi>();
let argumenTerakhir: unknown;
const host: JembatanOutboxNativeTerikatSesi = {
  async konteksSesiAktif() { return konteks ? { ...konteks } : null; },
  async simpanDalamSesiAktif(pesan) {
    argumenTerakhir = pesan;
    if (!konteks) return { berhasil: false };
    data.set(pesan.idPesan, { ...pesan });
    return { berhasil: true };
  },
  async daftarDalamSesiAktif() { return [...data.values()].map(p => ({ ...p })); },
  async hapusDalamSesiAktif(idPesan) { return { dihapus: data.delete(idPesan) }; },
};
const penyimpanan = new PenyimpananOutboxNativeTerikatSesi(host);
const pesan: PesanTertundaWebSocket = {
  idPesan: 'fase491-1', identitasPengguna: 'akun-a', acara: 'pesan_baru',
  ruang: 'ruang-uji', data: { isi: 'uji' }, dibuatPada: 100, percobaan: 0,
};

await penyimpanan.simpan(pesan);
assert.equal(Object.hasOwn(argumenTerakhir as object, 'identitasPengguna'), false,
  'identitas pengguna tidak boleh dikirim ke metode simpan native');
assert.deepEqual(await penyimpanan.daftar('akun-a'), [pesan]);
assert.equal(await penyimpanan.hapus('akun-a', pesan.idPesan), true);
assert.equal(await penyimpanan.hapus('akun-a', pesan.idPesan), false);

await assert.rejects(() => penyimpanan.daftar('akun-b'), /tidak cocok/i);
await assert.rejects(() => penyimpanan.simpan({ ...pesan, identitasPengguna: 'akun-b' }), /tidak cocok/i);
await assert.rejects(() => penyimpanan.hapus('akun-b', 'fase491-1'), /tidak cocok/i);

konteks = { identitasPengguna: 'akun-b', idSesi: 'sesi-b', generasi: 2 };
await assert.rejects(() => penyimpanan.daftar('akun-a'), /tidak cocok/i);
const pesanB = { ...pesan, idPesan: 'fase491-2', identitasPengguna: 'akun-b' };
await penyimpanan.simpan(pesanB);
assert.deepEqual(await penyimpanan.daftar('akun-b'), [{ ...pesanB }]);

konteks = null;
await assert.rejects(() => penyimpanan.daftar('akun-b'), /sesi autentikasi native/i);
await assert.rejects(() => penyimpanan.simpan({ ...pesanB, idPesan: 'fase491-3' }), /sesi autentikasi native/i);
assert.throws(() => new PenyimpananOutboxNativeTerikatSesi({} as never), /API outbox/i);
console.log('Fase 491: 14 pemeriksaan ruang sesi native outbox lulus.');
