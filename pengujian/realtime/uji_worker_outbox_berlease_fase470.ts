/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 470. */
import assert from 'node:assert/strict';
import { WorkerOutboxBerleaseRealtime } from '../../src/realtime/websocket/websocketLeasedOutboxWorker';
let owned=false,renew=0,released=0,prepared=0,processed=0,validasi=0;
let wake:(()=>void)|undefined;
const token={ruang:'ruang:uji',pemilik:'node-a',fencingToken:7,kedaluwarsaDalamMs:3000};
const lease={
 ambil:async()=>{if(owned)return null;owned=true;return token;},
 masihPemilik:async()=>owned,
 perbarui:async()=>{renew++;return owned;},
 lepas:async()=>{released++;owned=false;return true;},
} as any;
const worker=new WorkerOutboxBerleaseRealtime({
 lease,
 buatRelay:()=>({siapkan:async()=>{prepared++;},prosesBatch:async()=>{processed++;return {diambil:0,terbit:0,gagal:0};}} as any),
 jeda:async(_ms:number,signal:AbortSignal)=>new Promise<void>(resolve=>{
  wake=resolve;signal.addEventListener('abort',()=>resolve(),{once:true});
 }),
 validasiFencing:async(t)=>{validasi++;return t.fencingToken===7;},
});
assert.equal(await worker.mulai('ruang:uji','node-a'),true);
assert.equal(await worker.mulai('ruang:uji','node-a'),false);
assert.deepEqual(worker.daftar().map(x=>x.fencingToken),[7]);
await new Promise(resolve=>setTimeout(resolve,0));
assert.equal(prepared,1);assert.ok(processed>=1);assert.ok(validasi>=1);
assert.equal(await worker.berhenti('ruang:uji'),true);
assert.deepEqual(worker.daftar(),[]);assert.equal(released,1);
assert.equal(await worker.berhenti('ruang:uji'),false);
owned=true;
const worker2=new WorkerOutboxBerleaseRealtime({lease,buatRelay:()=>({siapkan:async()=>{},prosesBatch:async()=>({diambil:0,terbit:0,gagal:0})} as any),jeda:async(_ms:number,signal:AbortSignal)=>new Promise<void>(resolve=>signal.addEventListener('abort',()=>resolve(),{once:true}))} as any);
assert.equal(await worker2.mulai('ruang:uji','node-b'),false,'pemilik kedua ditolak oleh lease');
assert.ok(renew>=0&&wake);
console.log('Fase 470: 9 pemeriksaan integrasi lease-worker dan fencing selesai.');
