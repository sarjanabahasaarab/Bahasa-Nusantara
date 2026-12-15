/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 440 — uji tiket WebSocket sekali pakai.
 */
import assert from 'node:assert/strict';
import { PenyimpananTiketWebSocketSekaliPakai } from '../../src/realtime/websocket/websocketTicketStore';

let sekarang = 1_000;
let urutan = 0;
const buatPenyimpanan = (opsi: Record<string, unknown> = {}) =>
  new PenyimpananTiketWebSocketSekaliPakai({
    sekarang: () => sekarang,
    buatRahasia: () => (++urutan).toString(16).padStart(64, '0'),
    ...opsi,
  });

const store = buatPenyimpanan();
const terbit = store.terbitkan({ idPengguna: 'user-1', idSesi: 'session-1', cakupan: 'ws:connect' });
assert.equal(terbit.tiket.length, 64);
assert.equal(terbit.kedaluwarsaPada, 31_000);
assert.deepEqual(store.validasiDanKonsumsi(terbit.tiket, { cakupan: 'ws:connect', idSesi: 'session-1' }), {
  idPengguna: 'user-1', idSesi: 'session-1', cakupan: 'ws:connect', kedaluwarsaPada: 31_000,
});
assert.equal(store.validasiDanKonsumsi(terbit.tiket, { cakupan: 'ws:connect' }), null, 'tiket tidak boleh dipakai ulang');

const salahCakupan = store.terbitkan({ idPengguna: 'user-2', idSesi: 'session-2', cakupan: 'ws:connect' });
assert.equal(store.validasiDanKonsumsi(salahCakupan.tiket, { cakupan: 'admin:write' }), null);
assert.equal(store.validasiDanKonsumsi(salahCakupan.tiket, { cakupan: 'ws:connect' }), null, 'percobaan konteks salah tetap mengonsumsi tiket');

const sesiSalah = store.terbitkan({ idPengguna: 'user-3', idSesi: 'session-3', cakupan: 'ws:connect' });
assert.equal(store.validasiDanKonsumsi(sesiSalah.tiket, { cakupan: 'ws:connect', idSesi: 'session-lain' }), null);

const kedaluwarsa = store.terbitkan({ idPengguna: 'user-4', idSesi: 'session-4', cakupan: 'ws:connect', masaBerlakuMs: 50 });
sekarang += 50;
assert.equal(store.validasiDanKonsumsi(kedaluwarsa.tiket, { cakupan: 'ws:connect' }), null);

const sesiCabut = store.terbitkan({ idPengguna: 'user-5', idSesi: 'session-5', cakupan: 'ws:connect' });
assert.equal(store.cabutSesi('session-5'), 1);
assert.equal(store.validasiDanKonsumsi(sesiCabut.tiket, { cakupan: 'ws:connect' }), null);
assert.throws(() => store.terbitkan({ idPengguna: 'user-5', idSesi: 'session-5', cakupan: 'ws:connect' }), /dicabut/);

const bersaing = store.terbitkan({ idPengguna: 'user-6', idSesi: 'session-6', cakupan: 'ws:connect' });
const hasilBersaing = await Promise.all([
  Promise.resolve().then(() => store.validasiDanKonsumsi(bersaing.tiket, { cakupan: 'ws:connect' })),
  Promise.resolve().then(() => store.validasiDanKonsumsi(bersaing.tiket, { cakupan: 'ws:connect' })),
]);
assert.equal(hasilBersaing.filter(Boolean).length, 1, 'hanya satu konsumsi boleh berhasil');

const tiketAdapter = store.terbitkan({ idPengguna: 'user-adapter', idSesi: 'session-adapter', cakupan: 'ws:connect' });
const autentikator = store.buatAutentikator();
assert.deepEqual(autentikator(tiketAdapter.tiket, {}), {
  idPengguna: 'user-adapter', peran: 'pengguna', metadata: { idSesi: 'session-adapter' },
});
assert.equal(autentikator(tiketAdapter.tiket, {}), null, 'adapter autentikator juga mengonsumsi tiket sekali pakai');

const internal = (store as any).tiket as Map<string, unknown>;
for (const hash of internal.keys()) assert.equal(hash.length, 64);
assert.equal([...internal.keys()].includes(bersaing.tiket), false, 'rahasia mentah tidak boleh disimpan sebagai key');

const kapasitas = buatPenyimpanan({ kapasitasMaksimum: 1 });
kapasitas.terbitkan({ idPengguna: 'a', idSesi: 'sa', cakupan: 'ws' });
assert.throws(() => kapasitas.terbitkan({ idPengguna: 'b', idSesi: 'sb', cakupan: 'ws' }), /penuh/);

console.log('Fase 440: seluruh uji tiket WebSocket sekali pakai lulus.');
