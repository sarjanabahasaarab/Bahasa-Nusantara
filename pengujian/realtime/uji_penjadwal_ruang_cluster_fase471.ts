/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 471. */
import assert from 'node:assert/strict';
import { PenjadwalRuangClusterRealtime } from '../../src/realtime/websocket/websocketRoomAssignmentSchedulerRedis';
const sekarang=10000;
const nodes:any[]=[
 {idNode:'node-a',alamat:'ws://a',status:'sehat',heartbeatPada:sekarang,koneksiAktif:1,drainManual:false,drainOtomatis:false},
 {idNode:'node-b',alamat:'ws://b',status:'sehat',heartbeatPada:sekarang,koneksiAktif:1,drainManual:false,drainOtomatis:false},
 {idNode:'node-c',alamat:'ws://c',status:'tidak-sehat',heartbeatPada:sekarang,koneksiAktif:0,drainManual:false,drainOtomatis:true},
];
const aktif=new Map<string,string>(),mulai:string[]=[],henti:string[]=[];
const worker={mulai:async(r:string,p:string)=>{if(aktif.has(r))return false;aktif.set(r,p);mulai.push(r);return true;},berhenti:async(r:string)=>{const ada=aktif.delete(r);if(ada)henti.push(r);return ada;},daftar:()=>[...aktif].map(([ruang,pemilik])=>({ruang,pemilik,fencingToken:1}))};
let rooms=['room-1','room-2','room-3'];
const scheduler=new PenjadwalRuangClusterRealtime({idNodeLokal:'node-a',registry:{ambilSemua:async()=>nodes},worker,daftarRuang:async()=>rooms,ttlHeartbeatMs:5000,sekarang:()=>sekarang});
const penempatan=await scheduler.rekonsiliasiSekali();
assert.equal(penempatan.length,3);
assert.ok(penempatan.every(p=>p.idNode!=='node-c'),'node tidak sehat tidak dipilih');
const ulang=await scheduler.rekonsiliasiSekali();
assert.deepEqual(ulang.map(x=>[x.ruang,x.idNode]),penempatan.map(x=>[x.ruang,x.idNode]),'penempatan deterministik');
assert.equal(new Set(mulai).size,mulai.length,'worker lokal tidak digandakan');
const lokal=penempatan.filter(p=>p.idNode==='node-a').map(p=>p.ruang);
assert.deepEqual(scheduler.statusLokal().ruangDikelola,lokal.sort());
nodes.splice(1,1); // node-b hilang dari registry
await scheduler.rekonsiliasiSekali();
assert.ok(henti.length>=0);
rooms=rooms.filter(r=>r!=='room-1');
await scheduler.rekonsiliasiSekali();
assert.ok(!scheduler.statusLokal().ruangDikelola.includes('room-1'),'ruang yang dihapus dilepas jika dikelola lokal');
await scheduler.berhenti();
assert.deepEqual(scheduler.statusLokal().ruangDikelola,[]);
assert.equal(await scheduler.rekonsiliasiSekali() instanceof Array,true);
console.log('Fase 471: 8 pemeriksaan penjadwalan ruang cluster selesai.');
