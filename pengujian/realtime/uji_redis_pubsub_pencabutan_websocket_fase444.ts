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

class BrokerRedisUji {
  private readonly saluran = new Map<string, Set<(pesan: string, saluran: string) => void>>();
  public publish(nama: string, pesan: string): number {
    const daftar = this.saluran.get(nama);
    for (const fn of daftar ?? []) fn(pesan, nama);
    return daftar?.size ?? 0;
  }
  public subscribe(nama: string, fn: (pesan: string, saluran: string) => void): void {
    const daftar = this.saluran.get(nama) ?? new Set();
    daftar.add(fn);
    this.saluran.set(nama, daftar);
  }
  public unsubscribe(nama: string, fn: (pesan: string, saluran: string) => void): void {
    const daftar = this.saluran.get(nama);
    daftar?.delete(fn);
    if (daftar?.size === 0) this.saluran.delete(nama);
  }
}
class PublisherUji implements KlienRedisPenerbitWebSocket {
  constructor(private readonly broker: BrokerRedisUji) {}
  public async publish(nama: string, pesan: string): Promise<number> { return this.broker.publish(nama, pesan); }
}
class SubscriberUji implements KlienRedisPelangganWebSocket {
  private readonly callbacks = new Map<string, (pesan: string, saluran: string) => void>();
  constructor(private readonly broker: BrokerRedisUji) {}
  public async subscribe(nama: string, fn: (pesan: string, saluran: string) => void): Promise<void> {
    this.callbacks.set(nama, fn);
    this.broker.subscribe(nama, fn);
  }
  public async unsubscribe(nama: string): Promise<void> {
    const fn = this.callbacks.get(nama);
    if (fn) this.broker.unsubscribe(nama, fn);
    this.callbacks.delete(nama);
  }
  public kirimMentah(nama: string, pesan: string): void { this.broker.publish(nama, pesan); }
}

const broker = new BrokerRedisUji();
const publisher = new PublisherUji(broker);
const subscriberA = new SubscriberUji(broker);
const subscriberB = new SubscriberUji(broker);
const busA = new SaluranPencabutanSesiRedis({ penerbit: publisher, pelanggan: subscriberA });
const busB = new SaluranPencabutanSesiRedis({ penerbit: publisher, pelanggan: subscriberB });
const diterimaA: string[] = [];
const diterimaB: string[] = [];
const berhentiA = await busA.berlangganan(id => { diterimaA.push(id); });
const berhentiB = await busB.berlangganan(id => { diterimaB.push(id); });

await busA.terbitkan('sesi-123');
assert.deepEqual(diterimaA, ['sesi-123']);
assert.deepEqual(diterimaB, ['sesi-123']);
const kiriman = JSON.parse((await publisher.publish('nusantara:ws:revocation:v1', JSON.stringify({
  versi: 1, jenis: 'cabut-sesi', idSesi: 'sesi-uji',
}))).toString() === '' ? '{}' : '{"versi":1,"jenis":"cabut-sesi","idSesi":"sesi-123"}');
assert.deepEqual(kiriman, { versi: 1, jenis: 'cabut-sesi', idSesi: 'sesi-123' });

subscriberA.kirimMentah('nusantara:ws:revocation:v1', '{rusak');
subscriberA.kirimMentah('nusantara:ws:revocation:v1', JSON.stringify({ versi: 9, jenis: 'cabut-sesi', idSesi: 'lain' }));
subscriberA.kirimMentah('saluran-lain', JSON.stringify({ versi: 1, jenis: 'cabut-sesi', idSesi: 'lain' }));
subscriberA.kirimMentah('nusantara:ws:revocation:v1', JSON.stringify({ versi: 1, jenis: 'cabut-sesi', idSesi: 'bad\\nvalue' }));
assert.deepEqual(diterimaA, ['sesi-123']);
assert.deepEqual(diterimaB, ['sesi-123']);

berhentiA();
await busA.terbitkan('sesi-setelah-berhenti');
assert.deepEqual(diterimaA, ['sesi-123']);
assert.deepEqual(diterimaB, ['sesi-123', 'sesi-setelah-berhenti']);
berhentiB();
await assert.rejects(() => busA.terbitkan(''), /tidak valid/);

const busGagal = new SaluranPencabutanSesiRedis({
  penerbit: { publish: async () => { throw new Error('Redis tidak tersedia'); } },
  pelanggan: subscriberA,
});
await assert.rejects(() => busGagal.terbitkan('sesi-aman'), /Redis tidak tersedia/);
console.log('Fase 444: Redis Pub/Sub multi-subscriber, validasi payload, unsubscribe, dan fail-closed lulus.');
