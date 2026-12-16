/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 477. */
import assert from 'node:assert/strict';
import { PemulihWorkerOutboxFailoverRealtime } from '../../src/realtime/websocket/websocketOutboxFailoverRecovery';
let buat=0,aktif=0,maksAktif=0,bersih=0,jeda=0;
const statuses:string[]=[];
let putuskan:(()=>void)|undefined;
const controller=new AbortController();
const supervisor=new PemulihWorkerOutboxFailoverRealtime({
 jedaAwalMs:10,jedaMaksimumMs:20,
 buatSiklus:(generasi)=>{
  buat++;
  return {
   mulai:async(signal)=>{
    aktif++;maksAktif=Math.max(maksAktif,aktif);
    if(generasi===1)await new Promise<void>((resolve,reject)=>{
     putuskan=()=>{aktif--;reject(new Error('koneksi primary terputus'));};
     signal.addEventListener('abort',()=>{aktif--;resolve();},{once:true});
    });
    else await new Promise<void>(resolve=>signal.addEventListener('abort',()=>{aktif--;resolve();},{once:true}));
   },
   berhenti:async()=>{bersih++;},
  };
 },
 jeda:async(_ms,signal)=>{jeda++;if(!signal.aborted)await new Promise<void>(resolve=>setTimeout(resolve,0));},
 saatStatus:s=>statuses.push(s.status),
});
const running=supervisor.jalankan(controller.signal);
await new Promise(resolve=>setTimeout(resolve,0));
assert.equal(buat,1,'siklus awal dibuat');
assert.equal(aktif,1,'worker pertama aktif');
putuskan!();
await new Promise(resolve=>setTimeout(resolve,10));
assert.equal(buat,2,'worker dan adapter baru dibuat sesudah koneksi gagal');
assert.equal(maksAktif,1,'siklus lama harus berhenti sebelum siklus baru');
assert.equal(bersih,1,'resource siklus lama dibersihkan');
assert.ok(statuses.includes('memulihkan'));
controller.abort();
await running;
assert.equal(aktif,0,'worker terakhir berhenti');
assert.equal(bersih,2,'resource siklus terakhir dibersihkan');
assert.equal(statuses.at(-1),'berhenti');
assert.ok(jeda>=1);
assert.throws(()=>new PemulihWorkerOutboxFailoverRealtime({buatSiklus:()=>({mulai:async()=>{},berhenti:async()=>{}}),jedaAwalMs:0}),/Jeda awal/);
console.log('Fase 477: 9 pemeriksaan pemulihan worker, cleanup, serialisasi siklus, backoff, dan abort selesai.');
