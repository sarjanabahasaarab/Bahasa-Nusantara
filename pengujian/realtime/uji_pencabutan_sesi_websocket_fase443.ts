/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 443 — validasi sesi utama dan pencabutan lintas instance.
 */
import assert from 'node:assert/strict';
import { verifikasiSesiWebSocket, SaluranPencabutanSesiWebSocket } from '../../src/realtime/websocket/websocketSessionRevocation';

const profil = { idPengguna: 'pengguna-1', peran: 'pengguna', metadata: { idSesi: 'sesi-1' } };
assert.equal(await verifikasiSesiWebSocket(profil, undefined, {}), true);
assert.equal(await verifikasiSesiWebSocket(profil, () => true, {}), true);
assert.equal(await verifikasiSesiWebSocket(profil, () => false, {}), false);
assert.equal(await verifikasiSesiWebSocket(profil, () => { throw new Error('database down'); }, {}), false);
assert.equal(await verifikasiSesiWebSocket({ idPengguna: 'p1' }, () => true, {}), false);
assert.equal(await verifikasiSesiWebSocket(null, () => true, {}), false);

// Bus uji memodelkan kontrak Pub/Sub; adapter produksi menghubungkannya ke Redis.
class BusUji implements SaluranPencabutanSesiWebSocket {
  private readonly pendengar = new Set<(idSesi: string) => void | Promise<void>>();
  public async terbitkan(idSesi: string): Promise<void> {
    await Promise.all([...this.pendengar].map(fn => fn(idSesi)));
  }
  public berlangganan(fn: (idSesi: string) => void | Promise<void>): () => void {
    this.pendengar.add(fn);
    return () => this.pendengar.delete(fn);
  }
}
const bus = new BusUji();
const sesiDiputusA: string[] = [];
const sesiDiputusB: string[] = [];
const lepasA = bus.berlangganan(id => { sesiDiputusA.push(id); });
const lepasB = bus.berlangganan(id => { sesiDiputusB.push(id); });
await bus.terbitkan('sesi-dicabut');
assert.deepEqual(sesiDiputusA, ['sesi-dicabut']);
assert.deepEqual(sesiDiputusB, ['sesi-dicabut']);
lepasA();
await bus.terbitkan('sesi-kedua');
assert.deepEqual(sesiDiputusA, ['sesi-dicabut']);
assert.deepEqual(sesiDiputusB, ['sesi-dicabut', 'sesi-kedua']);
lepasB();
console.log('Fase 443: pemeriksaan sesi utama dan kontrak pencabutan lintas instance lulus.');
