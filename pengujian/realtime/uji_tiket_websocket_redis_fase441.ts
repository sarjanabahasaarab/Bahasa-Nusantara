/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 441 — kontrak adapter Redis untuk tiket WebSocket.
 */
import assert from 'node:assert/strict';
import { PenyimpananTiketWebSocketRedis } from '../../src/realtime/websocket/websocketRedisTicketStore';

class RedisPalsu {
  private nilai = new Map<string, { value: string; expires: number }>();
  private set = new Map<string, Set<string>>();
  async jalankan(args: readonly string[]): Promise<unknown> {
    const [cmd, ...a] = args;
    if (cmd === 'SET') {
      const [key, value, mode, ttl] = a;
      this.nilai.set(key, { value, expires: Date.now() + (mode === 'PX' ? Number(ttl) : 60_000) });
      return 'OK';
    }
    if (cmd === 'GET') {
      const item = this.nilai.get(a[0]);
      if (!item || item.expires <= Date.now()) { this.nilai.delete(a[0]); return null; }
      return item.value;
    }
    if (cmd === 'DEL') return this.nilai.delete(a[0]) ? 1 : 0;
    if (cmd === 'SREM') { this.set.get(a[0])?.delete(a[1]); return 1; }
    if (cmd !== 'EVAL') throw new Error('Perintah Redis palsu tidak didukung: ' + cmd);
    const script = a[0], jumlahKunci = Number(a[1]);
    const keys = a.slice(2, 2 + jumlahKunci), argv = a.slice(2 + jumlahKunci);
    if (script.includes("local created = redis.call('SET'")) {
      if (await this.jalankan(['GET', keys[2]])) return -1;
      if (await this.jalankan(['GET', keys[0]])) return 0;
      this.nilai.set(keys[0], { value: argv[0], expires: Date.now() + Number(argv[1]) });
      if (!this.set.has(keys[1])) this.set.set(keys[1], new Set());
      this.set.get(keys[1])!.add(argv[2]);
      return 1;
    }
    if (script.includes("local raw = redis.call('GET'")) {
      const raw = await this.jalankan(['GET', keys[0]]);
      if (typeof raw !== 'string') return null;
      await this.jalankan(['DEL', keys[0]]);
      this.set.get(keys[1])?.delete(argv[0]);
      if (await this.jalankan(['GET', keys[2]])) return null;
      const claim = JSON.parse(raw);
      if (claim.kedaluwarsaPada <= Number(argv[1]) || claim.cakupan !== argv[2] ||
          (argv[3] && claim.idSesi !== argv[3])) return null;
      return JSON.stringify(claim);
    }
    if (script.includes("local hashes = redis.call('SMEMBERS'")) {
      const hashes = [...(this.set.get(keys[0]) || [])];
      let removed = 0;
      for (const hash of hashes) removed += await this.jalankan(['DEL', argv[0] + hash]) as number;
      this.set.delete(keys[0]);
      this.nilai.set(keys[1], { value: '1', expires: Date.now() + Number(argv[1]) });
      return removed;
    }
    throw new Error('Skrip Lua tidak dikenal');
  }
}

let urutan = 0;
const redis = new RedisPalsu();
const store = new PenyimpananTiketWebSocketRedis({
  jalankanRedis: args => redis.jalankan(args),
  buatRahasia: () => (++urutan).toString(16).padStart(64, '0'),
});

const terbit = await store.terbitkan({
  idPengguna: 'user-redis', idSesi: 'session-redis', cakupan: 'ws:connect',
});
assert.equal(terbit.tiket.length, 64);
assert.deepEqual(await store.validasiDanKonsumsi(terbit.tiket, {
  cakupan: 'ws:connect', idSesi: 'session-redis',
}), {
  idPengguna: 'user-redis', idSesi: 'session-redis',
  cakupan: 'ws:connect', kedaluwarsaPada: terbit.kedaluwarsaPada,
});
assert.equal(await store.validasiDanKonsumsi(terbit.tiket, { cakupan: 'ws:connect' }), null);

const salahCakupan = await store.terbitkan({
  idPengguna: 'user-2', idSesi: 'session-2', cakupan: 'ws:connect',
});
assert.equal(await store.validasiDanKonsumsi(salahCakupan.tiket, { cakupan: 'admin' }), null);
assert.equal(await store.validasiDanKonsumsi(salahCakupan.tiket, { cakupan: 'ws:connect' }), null);

const tiketCabut = await store.terbitkan({
  idPengguna: 'user-3', idSesi: 'session-3', cakupan: 'ws:connect',
});
assert.equal(await store.cabutSesi('session-3'), 1);
assert.equal(await store.validasiDanKonsumsi(tiketCabut.tiket, { cakupan: 'ws:connect' }), null);
await assert.rejects(
  () => store.terbitkan({ idPengguna: 'user-3', idSesi: 'session-3', cakupan: 'ws:connect' }),
  /dicabut/,
);

const authTicket = await store.terbitkan({
  idPengguna: 'user-auth', idSesi: 'session-auth', cakupan: 'ws:connect',
});
const autentikator = store.buatAutentikator();
assert.deepEqual(await autentikator(authTicket.tiket, {}), {
  idPengguna: 'user-auth', peran: 'pengguna', metadata: { idSesi: 'session-auth' },
});
assert.equal(await autentikator(authTicket.tiket, {}), null);

console.log('Fase 441: kontrak adapter Redis tiket WebSocket lulus.');
