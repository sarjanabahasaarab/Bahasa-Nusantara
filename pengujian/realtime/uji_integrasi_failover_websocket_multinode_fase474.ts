/** @license SPDX-License-Identifier: Apache-2.0 — Uji integrasi Fase 474. */
import assert from 'node:assert/strict';
import { PengendaliFailoverRuangRealtime } from '../../src/realtime/websocket/websocketRoomFailoverCoordinator';
import { PelacakPemulihanKlienWebSocket } from '../../src/realtime/websocket/websocketClientRecoveryState';

let now=50_000;
const nodeA:any={idNode:'node-a',alamat:'wss://a/ws',status:'sehat',heartbeatPada:now,koneksiAktif:1,drainManual:false,drainOtomatis:false};
const nodeB:any={idNode:'node-b',alamat:'wss://b/ws',status:'sehat',heartbeatPada:now,koneksiAktif:3,drainManual:false,drainOtomatis:false};
let penempatan:any[]=[{ruang:'kelas-7',idNode:'node-b',alamat:nodeB.alamat,skor:'b'}];
let lease=false,leaseDitahan=false,mulai=0,berhenti=0;
const worker={
 mulai:async(ruang:string,pemilik:string)=>{mulai++;if(lease||leaseDitahan)return false;lease=true;return true;},
 berhenti:async()=>{berhenti++;lease=false;return true;},
 daftar:()=>lease?[{ruang:'kelas-7',pemilik:'node-a',fencingToken:17}]:[],
};
const event:any[]=[];
const failover=new PengendaliFailoverRuangRealtime({
 idNodeLokal:'node-a',registry:{ambilSemua:async()=>[nodeA,nodeB]},worker,
 ambilPenempatan:async()=>penempatan,ttlHeartbeatMs:3000,jedaFailoverMs:2000,
 sekarang:()=>now,saatFailover:e=>event.push(e),
});
await failover.rekonsiliasiSekali();
assert.equal(mulai,0,'node sehat tetap menjadi pemilik ruang');
nodeB.status='tidak-sehat';now+=10;
penempatan=[{ruang:'kelas-7',idNode:'node-a',alamat:nodeA.alamat,skor:'a'}];
await failover.rekonsiliasiSekali();
assert.equal(mulai,0,'tidak mengambil alih sebelum grace period');
assert.ok(event.some(e=>e.status==='menunggu'));
now+=2001;
await failover.rekonsiliasiSekali();
assert.equal(mulai,1,'node pengganti memperoleh lease setelah grace period');
assert.equal(event.at(-1).status,'berhasil');
await failover.rekonsiliasiSekali();
assert.equal(mulai,1,'rekonsiliasi tidak menggandakan worker lokal');

// Pemulihan klien pada node pengganti: satu ruang replay normal, satu ruang
// memiliki gap sehingga server mengirim snapshot terbaru.
const klien=new PelacakPemulihanKlienWebSocket();
klien.ikuti('kelas-7',4);klien.ikuti('projek:os',2);
const diterapkan=new Set<string>();
const urutanTerapkan:string[]=[];
const terapkan=(id:string)=>{if(!diterapkan.has(id)){diterapkan.add(id);urutanTerapkan.push(id);}};
const berhasil=await klien.pulihkan({
 idNodeTujuan:'node-a',
 pulihkanRuang:async({ruang,setelahUrutan,idNodeTujuan})=>{
  assert.equal(idNodeTujuan,'node-a','pemulihan harus menuju pemilik baru');
  if(ruang==='kelas-7'){
   // Replay kontinu: cursor 4 -> 5 -> 6.
   for(const p of [{id:'k5',urutan:5},{id:'k6',urutan:6}]){assert.equal(p.urutan, setelahUrutan+(p.urutan-4));terapkan(p.id);}
   return {ruang,cursorAkhir:6};
  }
  // Jurnal telah memangkas urutan 3; gap mengharuskan snapshot di urutan 9.
  const earliestAvailable=8;
  const gap=setelahUrutan<earliestAvailable-1;
  assert.equal(gap,true);
  terapkan('snapshot-projek-9');
  return {ruang,cursorAkhir:9};
 },
});
assert.equal(berhasil,true,'semua ruang berhasil dipulihkan');
assert.deepEqual(klien.ambilCursorRuang(),{'kelas-7':6,'projek:os':9});
assert.deepEqual(urutanTerapkan,['k5','k6','snapshot-projek-9']);

// Pengiriman ulang at-least-once tidak boleh menggandakan efek aplikasi.
terapkan('k6');terapkan('snapshot-projek-9');
assert.equal(urutanTerapkan.length,3,'deduplikasi ID pesan/snapshot mencegah efek ganda');

// Otorisasi gagal pada node baru: pemulihan ditolak dan cursor lama tidak berubah.
const sebelum=klien.ambilCursorRuang();
const ditolak=await klien.pulihkan({idNodeTujuan:'node-a',pulihkanRuang:async()=>{throw new Error('403 ruang tidak diizinkan');}});
assert.equal(ditolak,false);
assert.deepEqual(klien.ambilCursorRuang(),sebelum,'penolakan otorisasi tidak boleh memajukan cursor');

// Lease sibuk tetap mencegah dua worker aktif untuk ruang yang sama.
await worker.berhenti('kelas-7');leaseDitahan=true;
await failover.rekonsiliasiSekali();
assert.equal(mulai,2,'node mencoba lagi saat worker lokal tidak aktif');
assert.equal(event.at(-1).status,'ditolak-lease');
assert.equal(lease,false,'lease eksternal tidak direbut paksa');
await failover.berhenti();
assert.equal(failover.status().berjalan,false);
assert.ok(berhenti>=1);
console.log('Fase 474: uji integrasi multi-node, failover, replay, snapshot, deduplikasi, dan otorisasi selesai.');
