/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 445 — integrasi Redis nyata dan pemulihan subscription node-redis.
 * Memerlukan redis-server dan paket redis v5 tersedia di lingkungan uji.
 */
import assert from 'node:assert/strict';
import { spawn, type ChildProcess } from 'node:child_process';
import { setTimeout as jeda } from 'node:timers/promises';
import { createClient } from '@redis/client';
import { SaluranPencabutanSesiRedis, verifikasiSesiWebSocket } from '../../src/realtime/websocket/websocketSessionRevocation';

const port = Number(process.env.NUSANTARA_REDIS_TEST_PORT ?? 16379);
const url = `redis://127.0.0.1:${port}`;
let server: ChildProcess | undefined;

function mulaiRedis(): ChildProcess {
  const child = spawn('redis-server', ['--bind', '127.0.0.1', '--port', String(port), '--save', '', '--appendonly', 'no'], { stdio: 'ignore' });
  child.on('error', error => { throw error; });
  return child;
}
async function tungguKondisi(kondisi: () => boolean | Promise<boolean>, label: string, batasMs = 15_000): Promise<void> {
  const mulai = Date.now();
  while (Date.now() - mulai < batasMs) {
    try { if (await kondisi()) return; } catch { /* layanan sedang restart */ }
    await jeda(150);
  }
  throw new Error(`Batas waktu menunggu: ${label}`);
}
async function tungguPesan(pesan: string[], target: string): Promise<void> {
  await tungguKondisi(() => pesan.includes(target), `pesan ${target}`);
}

const publisher = createClient({ url, socket: { reconnectStrategy: (retries: number) => Math.min(retries * 100, 1000) } });
const subscriber = createClient({ url, socket: { reconnectStrategy: (retries: number) => Math.min(retries * 100, 1000) } });
publisher.on('error', () => {});
subscriber.on('error', () => {});
const diterima: string[] = [];
const diterimaSaatOffline: string[] = [];
let berhenti: (() => void) | undefined;

try {
  server = mulaiRedis();
  await tungguKondisi(async () => {
    const probe = createClient({ url, socket: { connectTimeout: 500 } });
    probe.on('error', () => {});
    try { await probe.connect(); await probe.ping(); return true; }
    catch { return false; }
    finally { if (probe.isOpen) await probe.quit(); }
  }, 'Redis pertama siap');

  await Promise.all([publisher.connect(), subscriber.connect()]);
  const saluran = new SaluranPencabutanSesiRedis({ penerbit: publisher, pelanggan: subscriber });
  berhenti = await saluran.berlangganan(id => { diterima.push(id); });
  await saluran.terbitkan('sesi-sebelum-restart');
  await tungguPesan(diterima, 'sesi-sebelum-restart');

  // Restart server Redis; node-redis harus reconnect dan memulihkan subscription.
  server.kill('SIGTERM');
  await new Promise<void>(resolve => server?.once('exit', () => resolve()));
  server = mulaiRedis();
  await tungguKondisi(() => publisher.isReady && subscriber.isReady, 'kedua client Redis tersambung kembali');
  await tungguKondisi(async () => (await publisher.ping()) === 'PONG', 'Redis pulih setelah restart');
  await saluran.terbitkan('sesi-setelah-restart');
  await tungguPesan(diterima, 'sesi-setelah-restart');

  assert.deepEqual(diterima, ['sesi-sebelum-restart', 'sesi-setelah-restart']);

  // Simulasikan satu node aplikasi tidak berlangganan ketika sesi dicabut.
  const subscriberOffline = createClient({ url });
  subscriberOffline.on('error', () => {});
  await subscriberOffline.connect();
  const busOffline = new SaluranPencabutanSesiRedis({ penerbit: publisher, pelanggan: subscriberOffline });
  const berhentiAwal = await busOffline.berlangganan(id => { diterimaSaatOffline.push(id); });
  await subscriberOffline.unsubscribe('nusantara:ws:revocation:v1');
  await saluran.terbitkan('sesi-dicabut-saat-node-offline');
  const berhentiBaru = await busOffline.berlangganan(id => { diterimaSaatOffline.push(id); });
  assert.deepEqual(diterimaSaatOffline, [], 'Pub/Sub tidak boleh mengirim ulang pesan yang terbit saat subscriber offline');

  const handshakeDiNodeOffline = await verifikasiSesiWebSocket(
    { idPengguna: 'pengguna-uji', metadata: { idSesi: 'sesi-dicabut-saat-node-offline' } },
    async profil => profil.metadata?.idSesi !== 'sesi-dicabut-saat-node-offline',
    {},
  );
  assert.equal(handshakeDiNodeOffline, false, 'otoritas sesi harus menolak handshake walau event Pub/Sub terlewat');
  berhentiAwal();
  berhentiBaru();
  if (subscriberOffline.isOpen) await subscriberOffline.quit();

  console.log('Fase 445: Redis nyata, multi-koneksi, restart/reconnect, pemulihan subscription, kehilangan event saat offline, dan penolakan handshake otoritatif berhasil.');
} finally {
  berhenti?.();
  if (subscriber.isOpen) await subscriber.quit();
  if (publisher.isOpen) await publisher.quit();
  if (server && server.exitCode === null) {
    server.kill('SIGTERM');
    await new Promise<void>(resolve => server?.once('exit', () => resolve()));
  }
}
