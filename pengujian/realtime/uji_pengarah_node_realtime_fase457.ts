/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 457 — uji drain dan pengalihan node.
 */
import assert from 'node:assert/strict';
import { PengarahKoneksiNodeRealtime, buatPengendaliDrainNodeRealtime, type NodeRealtimeTerdaftar } from '../../src/realtime/websocket/websocketNodeRouting';
let waktu = 10_000;
const node: NodeRealtimeTerdaftar[] = [
  { idNode: 'node-a', alamat: 'wss://a.invalid', status: 'sehat', heartbeatPada: 10_000, koneksiAktif: 2 },
  { idNode: 'node-b', alamat: 'wss://b.invalid', status: 'sehat', heartbeatPada: 10_000, koneksiAktif: 1 },
  { idNode: 'node-c', alamat: 'wss://c.invalid', status: 'tidak-sehat', heartbeatPada: 10_000, koneksiAktif: 0 },
  { idNode: 'node-d', alamat: 'wss://d.invalid', status: 'sehat', heartbeatPada: 1000, koneksiAktif: 0 },
];
const dikecualikan: string[] = [];
const pengarah = new PengarahKoneksiNodeRealtime({
  ambilNode: async () => node, ttlHeartbeatMs: 5000, sekarang: () => waktu,
  saatNodeDikecualikan: (id, alasan) => dikecualikan.push(id + ':' + alasan),
});
assert.deepEqual(await pengarah.pilihNode(), { idNode: 'node-b', alamat: 'wss://b.invalid' });
node[1].drainManual = true;
assert.deepEqual(await pengarah.pilihNode(), { idNode: 'node-a', alamat: 'wss://a.invalid' });
assert.ok(dikecualikan.includes('node-b:drain-manual'));
node[0].status = 'terdegradasi';
await assert.rejects(() => pengarah.pilihNode(), /Tidak ada node realtime sehat/);
node[0].status = 'sehat'; node[0].heartbeatPada = 10_001; waktu = 10_001;
assert.equal((await pengarah.pilihNode()).idNode, 'node-a');
const perubahan: unknown[][] = [];
const drain = buatPengendaliDrainNodeRealtime({ tandaiDrain: async (...args) => { perubahan.push(args); } });
await drain.perbaruiKesehatan('node-a', 'tidak-sehat');
await drain.perbaruiKesehatan('node-a', 'sehat');
assert.deepEqual(perubahan, [['node-a', true, 'tidak-sehat'], ['node-a', false, 'sehat']]);
console.log('Fase 457: drain dan pengalihan node realtime lulus.');
