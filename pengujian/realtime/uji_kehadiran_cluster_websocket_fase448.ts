/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 448 — lease node, beberapa koneksi, dan rekonsiliasi lintas server.
 */
import assert from 'node:assert/strict';
import {
  PenyimpanKehadiranWebSocketMemori,
  PenyimpanKehadiranWebSocketRedis,
  type KlienRedisKehadiranWebSocket,
  type IdentitasNodeWebSocket,
  type KoneksiWebSocketTerdaftar,
} from '../../src/realtime/websocket/websocketClusterPresence';

const nodeA: IdentitasNodeWebSocket = { idNode: 'server-a', idInstans: 'boot-001' };
const nodeB: IdentitasNodeWebSocket = { idNode: 'server-b', idInstans: 'boot-009' };
const koneksi = (node: IdentitasNodeWebSocket, idSesi: string, idKoneksi: string, kedaluwarsaPada: number): KoneksiWebSocketTerdaftar =>
  ({ ...node, idSesi, idKoneksi, kedaluwarsaPada });
let jumlah = 0;
async function uji(nama: string, fn: () => Promise<void>) {
  await fn(); jumlah++; console.log(`[LULUS] ${nama}`);
}

class RedisPalsu implements KlienRedisKehadiranWebSocket {
  readonly data = new Map<string, Map<string, number>>();
  async eval(script: string, opsi: { keys: string[]; arguments: string[] }): Promise<unknown> {
    const set = (key: string) => {
      const nilai = this.data.get(key) ?? new Map<string, number>();
      this.data.set(key, nilai); return nilai;
    };
    if (script.includes('NUSANTARA_WS_PRESENCE_HEARTBEAT_V1')) {
      const nodes = set(opsi.keys[0]);
      for (const key of [...nodes.keys()]) if (key.startsWith(opsi.arguments[2] + ':') && key !== opsi.arguments[0]) nodes.delete(key);
      nodes.set(opsi.arguments[0], Number(opsi.arguments[1])); return 1;
    }
    if (script.includes('NUSANTARA_WS_PRESENCE_REGISTER_V1')) {
      set(opsi.keys[0]).set(opsi.arguments[0], Number(opsi.arguments[1])); return 1;
    }
    if (script.includes('NUSANTARA_WS_PRESENCE_REMOVE_V1')) {
      return set(opsi.keys[0]).delete(opsi.arguments[0]) ? 1 : 0;
    }
    if (script.includes('NUSANTARA_WS_PRESENCE_RECONCILE_V1')) {
      const now = Number(opsi.arguments[0]);
      const nodes = set(opsi.keys[0]); const connections = set(opsi.keys[1]);
      for (const [key, expiry] of nodes) if (expiry <= now) nodes.delete(key);
      for (const [key, expiry] of connections) if (expiry <= now) connections.delete(key);
      let removed = 0;
      for (const raw of [...connections.keys()]) {
        const item = JSON.parse(raw);
        if (!nodes.has(`${item.idNode}:${item.idInstans}`)) { connections.delete(raw); removed++; }
      }
      return [[...nodes.keys()], [...connections.keys()], removed];
    }
    throw new Error('Skrip Redis tidak dikenal');
  }
}

await uji('heartbeat dan pendaftaran koneksi menghasilkan kehadiran aktif', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await store.perbaruiNode(nodeA, 1_000, 5_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-1', 4_000), 1_000);
  const hasil = await store.rekonsiliasi(2_000);
  assert.equal(hasil.nodeAktif.length, 1);
  assert.equal(hasil.koneksiAktif[0].idKoneksi, 'conn-1');
  assert.equal(hasil.koneksiDibuang, 0);
});

await uji('node yang lease-nya kedaluwarsa dan koneksinya dibersihkan', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await store.perbaruiNode(nodeA, 1_000, 2_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-1', 9_000), 1_000);
  const hasil = await store.rekonsiliasi(3_000);
  assert.equal(hasil.nodeAktif.length, 0);
  assert.equal(hasil.koneksiAktif.length, 0);
  assert.equal(hasil.koneksiDibuang, 1);
});

await uji('beberapa koneksi dan beberapa node untuk sesi yang sama tetap terpisah', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await store.perbaruiNode(nodeA, 10, 5_000);
  await store.perbaruiNode(nodeB, 10, 5_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-sama', 'conn-a', 4_000), 10);
  await store.daftarkanKoneksi(koneksi(nodeB, 'sesi-sama', 'conn-b', 4_000), 10);
  const hasil = await store.rekonsiliasi(20);
  assert.equal(hasil.koneksiAktif.length, 2);
  assert.deepEqual(new Set(hasil.koneksiAktif.map(x => x.idNode)), new Set(['server-a', 'server-b']));
});

await uji('restart node dengan generasi baru tidak menghidupkan koneksi proses lama', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await store.perbaruiNode(nodeA, 1_000, 10_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-lama', 9_000), 1_000);
  await store.perbaruiNode({ idNode: 'server-a', idInstans: 'boot-002' }, 2_000, 10_000);
  const hasil = await store.rekonsiliasi(2_100);
  assert.equal(hasil.nodeAktif.length, 1);
  assert.equal(hasil.koneksiAktif.length, 0);
  assert.equal(hasil.koneksiDibuang, 1);
});

await uji('disconnect eksplisit hanya menghapus koneksi yang dituju', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await store.perbaruiNode(nodeA, 1_000, 5_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-a', 4_000), 1_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-b', 4_000), 1_000);
  await store.hapusKoneksi({ ...nodeA, idSesi: 'sesi-1', idKoneksi: 'conn-a' });
  const hasil = await store.rekonsiliasi(2_000);
  assert.deepEqual(hasil.koneksiAktif.map(x => x.idKoneksi), ['conn-b']);
});

await uji('identitas, TTL, dan lease kedaluwarsa ditolak', async () => {
  const store = new PenyimpanKehadiranWebSocketMemori();
  await assert.rejects(() => store.perbaruiNode({ idNode: 'server:unsafe', idInstans: 'boot-1' }, 1, 2_000), /tidak valid/);
  await assert.rejects(() => store.perbaruiNode(nodeA, 1, 10), /TTL/);
  await assert.rejects(() => store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-1', 1_000), 1_000), /masih berlaku/);
});

await uji('adapter Redis menjalankan rekonsiliasi atomik dan membuang koneksi yatim', async () => {
  const redis = new RedisPalsu();
  const store = new PenyimpanKehadiranWebSocketRedis(redis);
  await store.perbaruiNode(nodeA, 1_000, 2_000);
  await store.daftarkanKoneksi(koneksi(nodeA, 'sesi-1', 'conn-a', 9_000), 1_000);
  await store.perbaruiNode({ idNode: 'server-a', idInstans: 'boot-002' }, 2_000, 5_000);
  const hasil = await store.rekonsiliasi(2_100);
  assert.equal(hasil.nodeAktif.length, 1);
  assert.equal(hasil.koneksiAktif.length, 0);
  assert.equal(hasil.koneksiDibuang, 1);
  const keys = [...redis.data.keys()];
  assert.equal(keys.length, 2);
  assert.equal(new Set(keys.map(x => x.match(/\{[^}]+\}/)?.[0])).size, 1, 'semua key memakai hash slot yang sama');
});

console.log(`Fase 448: ${jumlah}/7 pengujian lulus.`);
