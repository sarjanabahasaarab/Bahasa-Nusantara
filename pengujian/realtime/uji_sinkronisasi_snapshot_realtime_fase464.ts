/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 464. */
import assert from 'node:assert/strict';
import {KoordinatorSinkronisasiSnapshotRealtime} from '../../src/realtime/websocket/websocketSnapshotSyncCoordinator';
import type {PesanReplayRealtime} from '../../src/realtime/websocket/websocketMessageReplayRedis';
const buat=(n:number):PesanReplayRealtime<{teks:string}>=>({id:'m'+n,ruang:'ruang-a',urutan:n,dibuatPada:n,muatan:{teks:String(n)}});
const kiriman:string[]=[];let callback!:(p:PesanReplayRealtime<{teks:string}>)=>void;
const k=new KoordinatorSinkronisasiSnapshotRealtime({
 otorisasiRuang:({prinsipal,ruang})=>prinsipal==='sesi-valid'&&ruang==='ruang-a',
 langgani:async({terima})=>{callback=terima;return{urutanBatas:3,tutup(){kiriman.push('tutup')}}},
 replay:async({setelahUrutan})=>({ruang:'ruang-a',urutanAwal:1,urutanAkhir:3,adaGap:false,pesan:[2,3].filter(n=>n>setelahUrutan).map(buat)}),
 ambilSnapshot:async({ruang,sampaiUrutan})=>({ruang,urutan:sampaiUrutan,data:{ok:true}}),
 kirimSnapshot:({snapshot})=>kiriman.push('snapshot:'+snapshot.urutan),
 kirimPesan:({tahap,pesan})=>kiriman.push(tahap+':'+pesan.urutan)
});
const h=await k.sinkronkan({prinsipal:'sesi-valid',ruang:['ruang-a'],cursor:{'ruang-a':1}});
assert.equal(h[0].cursorAkhir,3);assert.deepEqual(kiriman,['replay:2','replay:3','tutup']);callback(buat(4));await Promise.resolve();await Promise.resolve();assert.ok(kiriman.includes('live:4'),'event live tetap diteruskan setelah sinkronisasi');
await assert.rejects(()=>k.sinkronkan({prinsipal:'palsu',ruang:['ruang-a'],cursor:{}}),/Akses ruang ditolak/);
const snap=new KoordinatorSinkronisasiSnapshotRealtime({
 otorisasiRuang:()=>true,langgani:async({terima})=>{terima(buat(4));terima(buat(5));return{urutanBatas:4,tutup(){}}},
 replay:async()=>({ruang:'ruang-a',urutanAwal:5,urutanAkhir:5,adaGap:true,pesan:[]}),
 ambilSnapshot:async({ruang,sampaiUrutan})=>({ruang,urutan:sampaiUrutan,data:{state:1}}),
 kirimSnapshot:({snapshot})=>kiriman.push('snapshot:'+snapshot.urutan),kirimPesan:({tahap,pesan})=>kiriman.push(tahap+':'+pesan.urutan)
});
const hs=await snap.sinkronkan({prinsipal:{id:'server'},ruang:['ruang-a'],cursor:{'ruang-a':1}});
assert.equal(hs[0].snapshot,true);assert.equal(hs[0].cursorAkhir,5);assert.equal(hs[0].jumlahLiveTertahan,1);
console.log('Fase 464: replay berurutan, otorisasi, snapshot, dan buffer live selesai.');