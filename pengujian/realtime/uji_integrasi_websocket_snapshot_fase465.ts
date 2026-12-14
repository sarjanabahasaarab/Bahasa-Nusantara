/** @license SPDX-License-Identifier: Apache-2.0 — Uji integrasi WebSocket Fase 465. */
import assert from 'node:assert/strict';
import * as net from 'node:net';
import {WebSocket} from 'ws';
import {ServerWebSocketNUSANTARA} from '../../src/realtime/websocket/websocketServer';
import {KoordinatorSinkronisasiSnapshotRealtime} from '../../src/realtime/websocket/websocketSnapshotSyncCoordinator';
const pesan=(n:number)=>({id:'pesan-'+n,ruang:'ruang-integrasi',urutan:n,dibuatPada:n,muatan:{isi:'pesan '+n}});
async function portKosong():Promise<number>{const s=net.createServer();await new Promise<void>(r=>s.listen(0,'127.0.0.1',r));const a=s.address();if(!a||typeof a==='string')throw new Error('Port uji tidak tersedia');const p=a.port;await new Promise<void>(r=>s.close(()=>r()));return p;}
const port=await portKosong();let callbackLive!:(p:any)=>void;
const koordinator=new KoordinatorSinkronisasiSnapshotRealtime({
 otorisasiRuang:({prinsipal,ruang})=>(prinsipal as any)?.idPengguna==='pengguna-uji'&&ruang==='ruang-integrasi',
 langgani:async({terima})=>{callbackLive=terima;return{urutanBatas:2,tutup(){}}},
 replay:async({setelahUrutan})=>{callbackLive(pesan(3));return{ruang:'ruang-integrasi',urutanAwal:1,urutanAkhir:2,adaGap:false,pesan:[1,2].filter(n=>n>setelahUrutan).map(pesan)};},
 ambilSnapshot:async({ruang,sampaiUrutan})=>({ruang,urutan:sampaiUrutan,data:{}}),
 kirimSnapshot:()=>{},kirimPesan:()=>{throw new Error('Keluaran per-koneksi harus menggantikan keluaran bawaan');}
});
const server=new ServerWebSocketNUSANTARA({
 autentikator:async token=>token==='token-uji-1234567890'?{idPengguna:'pengguna-uji',peran:'pengguna'}:null,
 otorisasiRuang:()=>true,koordinatorSinkronisasiRealtime:koordinator
});
let socket!:WebSocket;
const diterima:any[]=[];
const tunggu=(acara:string)=>new Promise<any>((resolve,reject)=>{const timer=setTimeout(()=>reject(new Error('Timeout menunggu '+acara)),5000);const cek=(m:any)=>{if(m.acara===acara){clearTimeout(timer);socket.off('message',handler);resolve(m);}};const handler=(raw:any)=>{try{cek(JSON.parse(raw.toString()));}catch{}};socket.on('message',handler);});
try{
 await server.mulai(port,'127.0.0.1');
 socket=new WebSocket('ws://127.0.0.1:'+port+'/ws',['nusantara-auth.token-uji-1234567890','nusantara-v1']);
 await new Promise<void>((resolve,reject)=>{socket.once('open',resolve);socket.once('error',reject);});
 socket.on('message',raw=>{try{diterima.push(JSON.parse(raw.toString()));}catch{}});
 const gabung=tunggu('respon_gabung');socket.send(JSON.stringify({tipe:'sistem',acara:'gabung_ruang',ruang:'ruang-integrasi',data:null,stempelWaktu:Date.now()}));assert.equal((await gabung).sukses,true);
 const selesai=tunggu('sinkronisasi_selesai');socket.send(JSON.stringify({tipe:'sistem',acara:'sinkronkan_ruang',data:{ruang:['ruang-integrasi'],cursor:{'ruang-integrasi':0}},stempelWaktu:Date.now()}));
 const hasil=await selesai;assert.equal(hasil.hasil[0].cursorAkhir,3);
 assert.deepEqual(diterima.filter(m=>m.acara==='pesan_realtime').map(m=>[m.tahap,m.data.urutan]),[['replay',1],['replay',2],['live',3]]);
 console.log('Fase 465: permintaan sinkronisasi WebSocket terautentikasi berhasil diintegrasikan.');
}finally{if(socket&&socket.readyState===WebSocket.OPEN)socket.close();await server.tutup();}