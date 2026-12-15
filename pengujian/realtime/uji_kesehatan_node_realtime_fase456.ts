/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 456 — uji pemantauan kesehatan node realtime.
 */
import assert from 'node:assert/strict';
import { PemantauKesehatanNodeRealtime } from '../../src/realtime/websocket/websocketNodeHealth';
let waktu = 1000;
let hasil = { redis: true, presence: true, autentikasi: true };
let panggilan = 0; let tugas: (() => void) | undefined;
const status: string[] = [];
const pemantau = new PemantauKesehatanNodeRealtime({
  periksa: async () => { panggilan++; return hasil; }, intervalMs: 1000, batasGagal: 2,
  sekarang: () => waktu, jadwalkan: fn => { tugas = fn; return () => { tugas = undefined; }; },
  saatStatus: x => status.push(x.status),
});
const stop = pemantau.mulai();
await new Promise(resolve => setImmediate(resolve));
assert.equal(pemantau.cuplikan().status, 'sehat');
assert.equal(pemantau.cuplikan().berhasilPada, 1000);
hasil = { redis: false, presence: true, autentikasi: true }; waktu = 2000;
await pemantau.periksaSekarang();
assert.equal(pemantau.cuplikan().status, 'terdegradasi');
assert.deepEqual(pemantau.cuplikan().alasan, ['redis']);
waktu = 3000; await pemantau.periksaSekarang();
assert.equal(pemantau.cuplikan().status, 'tidak-sehat');
assert.equal(pemantau.cuplikan().gagalBeruntun, 2);
hasil = { redis: true, presence: true, autentikasi: true }; waktu = 4000;
await pemantau.periksaSekarang();
assert.equal(pemantau.cuplikan().status, 'sehat');
assert.equal(pemantau.cuplikan().gagalBeruntun, 0);
assert.deepEqual(status, ['sehat', 'terdegradasi', 'tidak-sehat', 'sehat']);
stop(); assert.equal(pemantau.cuplikan().status, 'berhenti');
assert.equal(tugas, undefined); assert.ok(panggilan >= 4);
console.log('Fase 456: pemantauan kesehatan node realtime lulus.');
