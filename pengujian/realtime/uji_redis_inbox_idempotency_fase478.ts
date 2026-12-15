/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 478. */
import assert from 'node:assert/strict';
import { spawn, type ChildProcess } from 'node:child_process';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { createConnection } from 'node:net';
import { setTimeout as jeda } from 'node:timers/promises';
import { createRequire } from 'node:module';
interface RedisClient { on(event:'error',listener:(error:Error)=>void):this; connect():Promise<void>; ping():Promise<string>; sendCommand(args:string[]):Promise<unknown>; isOpen:boolean; quit():Promise<unknown>; }
const {createClient}=createRequire(import.meta.url)('redis') as {createClient:(options:{url:string;socket:{connectTimeout:number;reconnectStrategy:false}})=>RedisClient};
import { KotakMasukIdempotenRealtimeRedis } from '../../src/realtime/websocket/websocketRedisInboxIdempotency';

const port=Number(process.env.NUSANTARA_REDIS_INBOX_TEST_PORT??16478);
const url=`redis://127.0.0.1:${port}`;
const direktori=await mkdtemp(join(tmpdir(),'nusantara-redis-v478-'));
let server:ChildProcess|undefined;
const a=createClient({url,socket:{connectTimeout:1000,reconnectStrategy:false}});
const b=createClient({url,socket:{connectTimeout:1000,reconnectStrategy:false}});
a.on('error',()=>{});b.on('error',()=>{});
const eksekutor=(client:typeof a)=>(args:readonly string[])=>client.sendCommand([...args]);
const pemeriksaan:string[]=[];
function mulaiRedis():ChildProcess{
 const child=spawn('redis-server',['--bind','127.0.0.1','--port',String(port),'--protected-mode','yes','--dir',direktori,'--appendonly','yes','--appendfsync','always','--save',''],{stdio:'ignore'});
 child.on('error',()=>{});return child;
}
async function tungguPort():Promise<void>{
 const awal=Date.now();
 while(Date.now()-awal<10000){
  const tersedia=await new Promise<boolean>(resolve=>{
   const socket=createConnection({host:'127.0.0.1',port});
   socket.once('connect',()=>{socket.destroy();resolve(true);});
   socket.once('error',()=>{socket.destroy();resolve(false);});
  });
  if(tersedia)return;
  await jeda(50);
 }
 throw new Error('Redis inbox tidak membuka port tepat waktu.');
}
async function siap():Promise<void>{
 const awal=Date.now();
 while(Date.now()-awal<10000){try{if(await a.ping()==='PONG')return;}catch{}await jeda(50);}
 throw new Error('Redis inbox tidak siap.');
}
try{
 server=mulaiRedis();await tungguPort();await a.connect();await b.connect();await siap();
 const inboxA=new KotakMasukIdempotenRealtimeRedis({jalankanRedis:eksekutor(a),awalanKunci:'nusantara:phase478',retensiMs:60_000});
 const inboxB=new KotakMasukIdempotenRealtimeRedis({jalankanRedis:eksekutor(b),awalanKunci:'nusantara:phase478',retensiMs:60_000});

 const balapan=await Promise.all([
  inboxA.klaim({ruang:'ruang:umum',id:'pesan-1',token:'worker-a',leaseMs:500}),
  inboxB.klaim({ruang:'ruang:umum',id:'pesan-1',token:'worker-b',leaseMs:500}),
 ]);
 assert.equal(balapan.filter(x=>x==='diklaim').length,1,'tepat satu worker memperoleh klaim');
 assert.equal(balapan.filter(x=>x==='sedang_diproses').length,1,'worker lain melihat klaim aktif');
 pemeriksaan.push('klaim atomik lintas worker');

 const pemilik=balapan[0]==='diklaim'?'worker-a':'worker-b';
 const bukanPemilik=pemilik==='worker-a'?'worker-b':'worker-a';
 const inboxBukanPemilik=bukanPemilik==='worker-a'?inboxA:inboxB;
 assert.equal(await inboxBukanPemilik.tandaiSelesai({ruang:'ruang:umum',id:'pesan-1',token:bukanPemilik}),false,'token bukan pemilik tidak boleh menyelesaikan');
 const inboxPemilik=pemilik==='worker-a'?inboxA:inboxB;
 assert.equal(await inboxPemilik.tandaiSelesai({ruang:'ruang:umum',id:'pesan-1',token:pemilik}),true);
 assert.equal(await inboxA.klaim({ruang:'ruang:umum',id:'pesan-1',token:'worker-c'}),'selesai','pesan selesai dikenali sebagai duplikat');
 pemeriksaan.push('penyelesaian token dan deduplikasi permanen selama retensi');

 assert.equal(await inboxA.klaim({ruang:'ruang:umum',id:'pesan-2',token:'worker-old',leaseMs:150}),'diklaim');
 await jeda(220);
 assert.equal(await inboxB.klaim({ruang:'ruang:umum',id:'pesan-2',token:'worker-new',leaseMs:500}),'diklaim','worker baru mengambil klaim kedaluwarsa');
 assert.equal(await inboxA.tandaiSelesai({ruang:'ruang:umum',id:'pesan-2',token:'worker-old'}),false,'worker lama tidak boleh menyelesaikan setelah lease kedaluwarsa');
 assert.equal(await inboxB.tandaiSelesai({ruang:'ruang:umum',id:'pesan-2',token:'worker-new'}),true);
 pemeriksaan.push('pemulihan klaim kedaluwarsa dan penolakan worker usang');

 assert.equal(await inboxA.klaim({ruang:'ruang:umum',id:'pesan-3',token:'worker-release'}),'diklaim');
 assert.equal(await inboxB.lepas({ruang:'ruang:umum',id:'pesan-3',token:'worker-asing'}),false);
 assert.equal(await inboxA.lepas({ruang:'ruang:umum',id:'pesan-3',token:'worker-release'}),true);
 assert.equal(await inboxB.klaim({ruang:'ruang:umum',id:'pesan-3',token:'worker-retry'}),'diklaim');
 pemeriksaan.push('pelepasan klaim aman dan retry');

 assert.throws(()=>new KotakMasukIdempotenRealtimeRedis({jalankanRedis:eksekutor(a),retensiMs:0}),/Retensi/);
 await assert.rejects(()=>inboxA.klaim({ruang:'ruang:umum',id:'pesan-4',token:'worker-a',leaseMs:1}),/Lease/);
 console.log(`Fase 478: ${pemeriksaan.length} skenario Redis nyata lulus: ${pemeriksaan.join('; ')}.`);
}finally{
 // Tutup klien saat Redis masih hidup agar QUIT tidak menggantung.
 if(a.isOpen)await a.quit();if(b.isOpen)await b.quit();
 if(server&&server.exitCode===null){server.kill('SIGTERM');await new Promise<void>(resolve=>server!.once('exit',()=>resolve()));}
 await rm(direktori,{recursive:true,force:true});
}
