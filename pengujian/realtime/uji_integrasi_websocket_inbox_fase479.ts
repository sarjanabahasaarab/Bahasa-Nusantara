/** @license SPDX-License-Identifier: Apache-2.0 — Uji integrasi Fase 479. */
import assert from 'node:assert/strict';
import * as net from 'node:net';
import { WebSocket } from 'ws';
import { ServerWebSocketNUSANTARA } from '../../src/realtime/websocket/websocketServer';
import { BusPeristiwa } from '../../src/realtime/event/eventBus';
import type { PenyimpanInboxPesanWebSocket } from '../../src/realtime/types';

type Catatan={token:string;sampai:number;selesai:boolean};
class InboxUji implements PenyimpanInboxPesanWebSocket {
 private readonly data=new Map<string,Catatan>();
 async klaim(input:{ruang:string;id:string;token:string;leaseMs?:number}):Promise<'diklaim'|'sedang_diproses'|'selesai'>{
  const k=input.ruang+'|'+input.id,lama=this.data.get(k),now=Date.now();
  if(lama?.selesai)return 'selesai';
  if(lama&&lama.sampai>now)return 'sedang_diproses';
  this.data.set(k,{token:input.token,sampai:now+(input.leaseMs??30_000),selesai:false});
  return 'diklaim';
 }
 async tandaiSelesai(input:{ruang:string;id:string;token:string}):Promise<boolean>{
  const x=this.data.get(input.ruang+'|'+input.id);
  if(!x||x.token!==input.token||x.sampai<=Date.now())return false;
  x.selesai=true;return true;
 }
 async lepas(input:{ruang:string;id:string;token:string}):Promise<boolean>{
  const k=input.ruang+'|'+input.id,x=this.data.get(k);
  if(!x||x.token!==input.token)return false;
  this.data.delete(k);return true;
 }
}
async function portKosong():Promise<number>{
 const s=net.createServer();await new Promise<void>(r=>s.listen(0,'127.0.0.1',r));
 const a=s.address();if(!a||typeof a==='string')throw new Error('Port uji tidak tersedia');
 const p=a.port;await new Promise<void>(r=>s.close(()=>r()));return p;
}
async function sambung(port:number,token:string):Promise<WebSocket>{
 const ws=new WebSocket(`ws://127.0.0.1:${port}/ws`,[`nusantara-auth.${token}`,'nusantara-v1']);
 await new Promise<void>((resolve,reject)=>{ws.once('open',resolve);ws.once('error',reject);});return ws;
}
function kirimDanTunggu(ws:WebSocket,pesan:unknown,acara:string):Promise<any>{
 return new Promise((resolve,reject)=>{
  const terlihat:string[]=[];
  const timer=setTimeout(()=>{ws.off('message',handler);reject(new Error('Timeout menunggu '+acara+'; respons: '+terlihat.join(' | ')));},5000);
  const handler=(raw:Buffer)=>{try{const v=JSON.parse(raw.toString());terlihat.push(JSON.stringify(v));if(v.acara===acara||v.acara==='pesan_gagal'||v.acara==='pesan_ditolak'){clearTimeout(timer);ws.off('message',handler);resolve(v);}}catch{}};
  ws.on('message',handler);ws.send(JSON.stringify(pesan));
 });
}
const port=await portKosong(),inbox=new InboxUji(),server=new ServerWebSocketNUSANTARA({
 autentikator:async token=>token==='token-uji-1234567890'?{idPengguna:'pengguna-a',peran:'pengguna'}:
  token==='token-uji-2234567890'?{idPengguna:'pengguna-b',peran:'pengguna'}:null,
 otorisasiRuang:()=>true,kotakMasukIdempotenRealtime:inbox,
},new BusPeristiwa({pencatatGalat:()=>{}}));
const socketA=await (async()=>{await server.mulai(port,'127.0.0.1');return sambung(port,'token-uji-1234567890');})();
let socketB:WebSocket|undefined;
let jumlahDiproses=0;
server.busPeristiwa.dengarkan('ws:pesan',async ev=>{jumlahDiproses++;assert.ok((ev.payload as any).idPesan);});
try{
 socketB=await sambung(port,'token-uji-1234567890');
 const pesan={tipe:'event',acara:'pesan_baru',idPesan:'pesan-unik-1',ruang:'ruang-obrolan',data:{teks:'halo'},stempelWaktu:Date.now()};
 // Worker lain sedang memegang ID ini: server tidak boleh menerbitkan ulang.
 await inbox.klaim({ruang:'pengguna:pengguna-a:ruang:ruang-obrolan',id:'pesan-pending',token:'worker-lain'});
 const tertahan=await kirimDanTunggu(socketA,{...pesan,idPesan:'pesan-pending'},'pesan_diakui');
 assert.equal(tertahan.status,'sedang_diproses');
 assert.equal(jumlahDiproses,0,'pesan dengan klaim aktif tidak boleh diterbitkan');
 const pertama=await kirimDanTunggu(socketA,pesan,'pesan_diakui');
 assert.equal(pertama.acara,'pesan_diakui',JSON.stringify(pertama));
 assert.equal(pertama.status,'diterima');
 assert.equal(jumlahDiproses,1);
 const duplikat=await kirimDanTunggu(socketB,pesan,'pesan_diakui');
 assert.equal(duplikat.status,'duplikat');
 assert.equal(jumlahDiproses,1,'event yang sama tidak boleh diproses dua kali pada retry koneksi');
 console.log('Fase 479: penerima WebSocket mengakui duplikat lintas koneksi pengguna.');

 const socketPenggunaB=await sambung(port,'token-uji-2234567890');
 try{
  const lintasPengguna=await kirimDanTunggu(socketPenggunaB,pesan,'pesan_diakui');
  assert.equal(lintasPengguna.status,'diterima','ID sama dari pengguna berbeda memiliki ruang deduplikasi terpisah');
  assert.equal(jumlahDiproses,2);
 }finally{socketPenggunaB.close();}

 let percobaanHandler=0;
 const cabutListener=server.busPeristiwa.dengarkan('ws:pesan',async ev=>{
  if((ev.payload as any).idPesan==='pesan-retry'){
   percobaanHandler++;
   if(percobaanHandler===1)throw new Error('Simulasi handler bisnis gagal sementara');
  }
 });
 const gagalPertama=await kirimDanTunggu(socketA,{...pesan,idPesan:'pesan-retry'},'pesan_diakui');
 assert.equal(gagalPertama.acara,'pesan_gagal','kegagalan handler harus menggagalkan ACK dan melepas klaim');
 const cobaUlang=await kirimDanTunggu(socketA,{...pesan,idPesan:'pesan-retry'},'pesan_diakui');
 assert.equal(cobaUlang.status,'diterima','retry setelah handler pulih harus berhasil');
 assert.equal(percobaanHandler,2,'handler dicoba ulang setelah kegagalan');
 cabutListener();
 const invalid=await kirimDanTunggu(socketA,{...pesan,idPesan:undefined},'pesan_ditolak');
 assert.equal(invalid.kode,'IDEMPOTENSI_MEMBUTUHKAN_SESI_DAN_ID_PESAN_VALID');
 assert.equal(jumlahDiproses,4,'pesan tanpa ID stabil tidak boleh diteruskan ketika inbox aktif');
 console.log('Fase 479: isolasi identitas pengguna dan validasi ID pesan lulus.');
}finally{
 for(const ws of [socketA,socketB])if(ws&&ws.readyState===WebSocket.OPEN)ws.close();
 await server.tutup();
}
console.log('Fase 479: 6 pemeriksaan integrasi penerima WebSocket lulus.');
