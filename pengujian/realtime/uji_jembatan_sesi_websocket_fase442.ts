/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 442 — uji integrasi sesi autentikasi dan tiket WebSocket.
 */
import assert from 'node:assert/strict';
import { AdaptorSQLite } from '../../src/database';
import { LayananAutentikasi } from '../../src/autentikasi/layanan';
import { PenyimpananTiketWebSocketSekaliPakai } from '../../src/realtime/websocket/websocketTicketStore';
import { PenghubungSesiTiketWebSocket } from '../../src/realtime/websocket/websocketSessionBridge';

const db = new AdaptorSQLite();
db.buka({ jalur: ':memory:' });
const auth = new LayananAutentikasi(db);
auth.inisialisasiSkema();
const registrasi = auth.registrasi('fase442', 'fase442@nusantara.id', 'PasswordKuat123');
assert.ok(registrasi.pengguna);
const login = auth.login('fase442', 'PasswordKuat123');
assert.ok(login.tokenSesi);
const store = new PenyimpananTiketWebSocketSekaliPakai();
const koneksiDiputus: string[] = [];
const bridge = new PenghubungSesiTiketWebSocket({
  layananAutentikasi: auth, penyimpananTiket: store,
  putusKoneksiSesi: id => { koneksiDiputus.push(id); return 1; },
});

const tiket = await bridge.terbitkan(login.tokenSesi!);
assert.equal(tiket.tiket.length, 64);
const sesi = auth.validasiSesi(login.tokenSesi!);
assert.ok(sesi);
assert.equal(store.validasiDanKonsumsi(tiket.tiket, {
  cakupan: 'ws:connect', idSesi: sesi!.id,
})?.idPengguna, String(registrasi.pengguna!.id));

const tiketLogout = await bridge.terbitkan(login.tokenSesi!);
assert.equal(await bridge.logout(login.tokenSesi!), true);
assert.equal(koneksiDiputus.at(-1), sesi!.id);
assert.equal(store.validasiDanKonsumsi(tiketLogout.tiket, { cakupan: 'ws:connect' }), null);
assert.equal(auth.validasiSesi(login.tokenSesi!), null);

const loginBaru = auth.login('fase442', 'PasswordKuat123');
const tiketSebelumRotasi = await bridge.terbitkan(loginBaru.tokenSesi!);
const hasilRotasi = await bridge.rotasiSesi(loginBaru.tokenSesi!);
assert.ok(hasilRotasi?.token);
assert.equal(store.validasiDanKonsumsi(tiketSebelumRotasi.tiket, { cakupan: 'ws:connect' }), null);
assert.ok(auth.validasiSesi(hasilRotasi!.token));
await assert.rejects(() => bridge.terbitkan('token-palsu'), /tidak valid/);
console.log('Fase 442: integrasi siklus hidup sesi WebSocket lulus.');
