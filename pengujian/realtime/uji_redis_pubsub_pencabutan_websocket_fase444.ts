/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 444 — uji adapter Redis Pub/Sub dengan klien tiruan node-redis.
 */
import assert from 'node:assert/strict';
import {
  SaluranPencabutanSesiRedis,
  KlienRedisPenerbitWebSocket,
  KlienRedisPelangganWebSocket,
} from '../../src/realtime/websocket/websocketSessionRevocation';

class RedisUji implements KlienRedisPenerbitWebSocket, KlienRedisPelangganWebSocket {
  private readonly pendengar = new Set<(pesan: string, saluran: string) => void>();
  public readonly terbitan: Array<{ saluran: string; pesan: string }> = [];
  public async publish(saluran: string, pesan: string): Promise<number> {
    this.terbitan.push({ saluran, pesan });
    for (const fn of [...this.pendengar]) fn(pesan, saluran);
    return this.pendengar.size;
  }
  public async subscribe(saluran: string, fn: (pesan: string, saluran: string) => void): Promise<void> {
    this.pendengar.add(fn);
  }
  public async unsubscribe(_saluran: string): Promise<void> {
    this.pendengar.clear();
  }
  public kirimMentah(saluran: string, pesan: string): void {
    for (const fn of [...this.pendengar]) fn(pesan, saluran);
  }
}

const redis = new RedisUji();
const busA = new SaluranPencabutanSesiRedis({ penerbit: redis, pelanggan: redis });
const diterima: string[] = [];
const berhenti = await busA.berlangganan(id => { diterima.push(id); });
await busA.terbitkan('sesi-123');
assert.deepEqual(diterima, ['sesi-123']);
const kiriman = JSON.parse(redis.terbitan[0].pesan);
assert.deepEqual(kiriman, { versi: 1, jenis: 'cabut-sesi', idSesi: 'sesi-123' });

redis.kirimMentah('nusantara:ws:revocation:v1', '{rusak');
redis.kirimMentah('nusantara:ws:revocation:v1', JSON.stringify({ versi: 9, jenis: 'cabut-sesi', idSesi: 'lain' }));
redis.kirimMentah('saluran-lain', JSON.stringify({ versi: 1, jenis: 'cabut-sesi', idSesi: 'lain' }));
redis.kirimMentah('nusantara:ws:revocation:v1', JSON.stringify({ versi: 1, jenis: 'cabut-sesi', idSesi: 'bad\\nvalue' }));
assert.deepEqual(diterima, ['sesi-123']);

berhenti();
await busA.terbitkan('sesi-setelah-berhenti');
assert.deepEqual(diterima, ['sesi-123']);
await assert.rejects(() => busA.terbitkan(''), /tidak valid/);

const redisGagal = {
  publish: async () => { throw new Error('Redis tidak tersedia'); },
};
const busGagal = new SaluranPencabutanSesiRedis({
  penerbit: redisGagal,
  pelanggan: redis,
});
await assert.rejects(() => busGagal.terbitkan('sesi-aman'), /Redis tidak tersedia/);

console.log('Fase 444: adapter Redis Pub/Sub lulus untuk publikasi, validasi pesan, unsubscribe, dan fail-closed.');
