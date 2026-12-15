/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 468. */
import assert from 'node:assert/strict';
import { ManajerWorkerOutboxRealtime } from '../../src/realtime/websocket/websocketOutboxWorkerManager';
let siapkan=0,proses=0;
let lepasJeda:(()=>void)|undefined;
const manajer=new ManajerWorkerOutboxRealtime({
 buatRelay:()=>({
  siapkan:async()=>{siapkan++;},
  prosesBatch:async()=>{proses++;return {diambil:0,terbit:0,gagal:0};},
 } as any),
 jeda:async(_ms,signal)=>new Promise<void>(resolve=>{
  lepasJeda=resolve;signal.addEventListener('abort',()=>resolve(),{once:true});
 }),
 jedaAwalMs:10,jedaMaksMs:100,
});
const satu=manajer.mulai('ruang:umum','node-a');
await new Promise(resolve=>setTimeout(resolve,0));
assert.deepEqual(manajer.daftar(),['ruang:umum']);
const dua=manajer.mulai('ruang:umum','node-a');
assert.equal(satu,dua,'worker ruang yang sama tidak boleh diduplikasi');
await new Promise(resolve=>setTimeout(resolve,0));
assert.equal(siapkan,1);
assert.ok(proses>=1);
assert.equal(await manajer.berhenti('ruang:umum'),true);
await satu;
assert.deepEqual(manajer.daftar(),[]);
assert.equal(await manajer.berhenti('ruang:umum'),false);
assert.throws(()=>manajer.mulai(' ruang:umum ','node-a'),/ruang/);
assert.throws(()=>new ManajerWorkerOutboxRealtime({buatRelay:()=>({} as any),jedaAwalMs:100,jedaMaksMs:10}),/jeda/);
console.log('Fase 468: 8 pemeriksaan lifecycle worker, deduplikasi, dan penghentian selesai.');
