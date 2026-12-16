/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 454 — pencabutan perangkat menyebar ke semua node.
 */
import assert from 'node:assert/strict';
import {
  buatJembatanPencabutanPerangkatLintasNode,
  SaluranPencabutanSesiWebSocket,
} from '../../src/realtime/websocket/websocketSessionRevocation';

class BusMemori implements SaluranPencabutanSesiWebSocket {
  private pendengar = new Set<(id: string) => void | Promise<void>>();
  async terbitkan(id: string) { await Promise.all([...this.pendengar].map(fn => fn(id))); }
  berlangganan(fn: (id: string) => void | Promise<void>) { this.pendengar.add(fn); return () => this.pendengar.delete(fn); }
}
const bus = new BusMemori();
const pusat = new Set(['sesi-'+ 'a'.repeat(8)]);
const diputusA:string[]=[]; const diputusB:string[]=[];
const nodeA=buatJembatanPencabutanPerangkatLintasNode({saluran:bus,cabutSesiPusat:async id=>{if(!pusat.delete(id))throw new Error('sesi tidak ada');},putusSesiLokal:id=>{diputusA.push(id);}});
const nodeB=buatJembatanPencabutanPerangkatLintasNode({saluran:bus,cabutSesiPusat:async()=>{throw new Error('tidak dipanggil pada subscriber');},putusSesiLokal:id=>{diputusB.push(id);}});
const stopA=await nodeA.mulai(); const stopB=await nodeB.mulai();
const target='sesi-'+'a'.repeat(8);
await nodeA.cabutSesi(target);
assert.equal(pusat.has(target),false);
assert.deepEqual(diputusA,[target]); assert.deepEqual(diputusB,[target]);
await assert.rejects(()=>nodeA.cabutSesi(target),/sesi tidak ada/);
assert.deepEqual(diputusA,[target]); assert.deepEqual(diputusB,[target]);
stopA();
await bus.terbitkan('sesi-'+'b'.repeat(8));
assert.deepEqual(diputusA,[target]); assert.deepEqual(diputusB,[target,'sesi-'+'b'.repeat(8)]);
stopB();
const gagal=buatJembatanPencabutanPerangkatLintasNode({saluran:{terbitkan:async()=>{throw new Error('redis down');},berlangganan:async()=>()=>{}},cabutSesiPusat:async()=>{},putusSesiLokal:()=>{}});
await assert.rejects(()=>gagal.cabutSesi(target),/redis down/);
console.log('Fase 454: 6 pemeriksaan lintas-node lulus.');
