/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 475 — pengujian lease/fencing menggunakan server Redis sungguhan.
 * Membutuhkan redis-server dan paket redis v5.
 */
import assert from 'node:assert/strict';
import { spawn, type ChildProcess } from 'node:child_process';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { setTimeout as jeda } from 'node:timers/promises';
import { createClient } from '@redis/client';
import { LeaseKepemilikanRuangRedis } from '../../src/realtime/websocket/websocketRoomOwnershipLeaseRedis';

const port=Number(process.env.NUSANTARA_REDIS_LEASE_TEST_PORT??16475);
const url=`redis://127.0.0.1:${port}`;
const direktori=await mkdtemp(join(tmpdir(),'nusantara-redis-v475-'));
let server:ChildProcess|undefined;
const klienA=createClient({url,socket:{connectTimeout:1000,reconnectStrategy:(retries:number)=>Math.min(retries*100,1000)}});
const klienB=createClient({url,socket:{connectTimeout:1000,reconnectStrategy:false}});
klienA.on('error',()=>{});klienB.on('error',()=>{});
const eksekutor=(client:typeof klienA)=>(args:readonly string[])=>client.sendCommand([...args]);
function mulaiRedis():ChildProcess{
 const child=spawn('redis-server',[
  '--bind','127.0.0.1','--port',String(port),'--protected-mode','yes',
  '--dir',direktori,'--appendonly','yes','--appendfsync','always',
  '--appenddirname','appendonlydir','--dbfilename','dump.rdb','--save','',
 ],{stdio:'ignore'});
 child.on('error',()=>{});
 return child;
}
async function tungguRedis(client:typeof klienA,label:string):Promise<void>{
 const awal=Date.now();
 while(Date.now()-awal<15000){
  try{if(await client.ping()==='PONG')return;}catch{}
  await jeda(100);
 }
 throw new Error(`Timeout Redis: ${label}`);
}
async function hentikanRedis():Promise<void>{
 if(!server||server.exitCode!==null)return;
 const child=server;
 await new Promise<void>((resolve,reject)=>{
  const timer=setTimeout(()=>{child.kill('SIGKILL');reject(new Error('Redis tidak berhenti tepat waktu'));},5000);
  child.once('exit',()=>{clearTimeout(timer);resolve();});
  child.kill('SIGTERM');
 });
}
const pemeriksaan:string[]=[];
try{
 server=mulaiRedis();
 await klienA.connect();await klienB.connect();
 await tungguRedis(klienA,'server pertama siap');
 const leaseA=new LeaseKepemilikanRuangRedis({jalankanRedis:eksekutor(klienA),awalanKunci:'nusantara:phase475',ttlMs:1500});
 const leaseB=new LeaseKepemilikanRuangRedis({jalankanRedis:eksekutor(klienB),awalanKunci:'nusantara:phase475',ttlMs:1500});

 // Dua proses/node berlomba mengambil ruang yang sama. Lua harus memberi tepat satu pemenang.
 const hasilBalapan=await Promise.all([
  leaseA.ambil('ruang:kelas-7','node-a'),
  leaseB.ambil('ruang:kelas-7','node-b'),
 ]);
 assert.equal(hasilBalapan.filter(Boolean).length,1,'hanya satu node memperoleh lease');
 pemeriksaan.push('akuisisi atomik dua node');
 const tokenLama=(hasilBalapan[0]??hasilBalapan[1])!;
 const pemilikLama=tokenLama.pemilik==='node-a'?leaseA:leaseB;
 const pemilikLain=tokenLama.pemilik==='node-a'?leaseB:leaseA;
 assert.equal(await pemilikLama.masihPemilik(tokenLama),true);
 assert.equal(await pemilikLain.ambil('ruang:kelas-7',tokenLama.pemilik==='node-a'?'node-b':'node-a'),null);
 assert.equal(await pemilikLain.lepas({...tokenLama,pemilik:tokenLama.pemilik==='node-a'?'node-b':'node-a'}),false,'token dengan identitas pemilik yang dipalsukan tidak dapat melepas lease');
 pemeriksaan.push('isolasi pemilik dan penolakan pelepasan asing');

 // Perpanjangan lease harus tetap menjaga fencing token yang sama.
 assert.equal(await pemilikLama.perbarui(tokenLama),true);
 assert.equal(await pemilikLama.masihPemilik(tokenLama),true);
 pemeriksaan.push('heartbeat perpanjangan lease');

 // Setelah TTL habis, node kedua dapat mengambil alih dengan fencing token lebih tinggi.
 await jeda(1650);
 assert.equal(await pemilikLama.masihPemilik(tokenLama),false);
 const tokenBaru=await pemilikLain.ambil('ruang:kelas-7',tokenLama.pemilik==='node-a'?'node-b':'node-a');
 assert.ok(tokenBaru);
 assert.ok(tokenBaru.fencingToken>tokenLama.fencingToken,'fencing token meningkat setelah lease kedaluwarsa');
 assert.equal(await pemilikLama.perbarui(tokenLama),false,'pemilik lama tidak dapat menghidupkan lease kedaluwarsa');
 assert.equal(await pemilikLama.lepas(tokenLama),false,'token lama tidak dapat melepas lease baru');
 pemeriksaan.push('kedaluwarsa, takeover, fencing monotonik');

 // Redis restart dengan AOF aktif: token/counter dan lease yang masih hidup harus pulih.
 await hentikanRedis();
 server=mulaiRedis();
 await tungguRedis(klienA,'Redis pulih setelah restart');
 if(!klienB.isOpen) await klienB.connect();
 await tungguRedis(klienB,'klien kedua tersambung kembali setelah restart');
 assert.equal(await pemilikLain.masihPemilik(tokenBaru),true,'lease aktif harus tetap dikenali setelah restart AOF');
 const pemilikKetiga=tokenBaru.pemilik==='node-a'?'node-b':'node-a';
 const tokenDitolak=await (tokenBaru.pemilik==='node-a'?leaseB:leaseA).ambil('ruang:kelas-7',pemilikKetiga);
 assert.equal(tokenDitolak,null,'node lain tetap ditolak setelah Redis restart');
 pemeriksaan.push('pemulihan AOF dan kontinuitas lease');

 // Lepas secara sah, lalu token berikutnya harus lebih tinggi dari token yang tersimpan.
 assert.equal(await pemilikLain.lepas(tokenBaru),true);
 const tokenSetelahRestart=await pemilikLama.ambil('ruang:kelas-7',tokenLama.pemilik);
 assert.ok(tokenSetelahRestart);
 assert.ok(tokenSetelahRestart.fencingToken>tokenBaru.fencingToken,'counter fencing bertahan setelah restart');
 pemeriksaan.push('counter fencing persisten pascarestart');
 assert.equal(await pemilikLama.lepas(tokenSetelahRestart),true);

 console.log(`Fase 475: ${pemeriksaan.length} skenario Redis nyata lulus: ${pemeriksaan.join('; ')}.`);
}finally{
 await hentikanRedis().catch(()=>{});
 // Setelah restart Redis, klien dapat berada pada status reconnecting.
 // destroy() menutup socket segera dan tidak menunggu perintah QUIT yang tak akan terjawab.
 if(klienA.isOpen)klienA.destroy();
 if(klienB.isOpen)klienB.destroy();
 await rm(direktori,{recursive:true,force:true});
}
