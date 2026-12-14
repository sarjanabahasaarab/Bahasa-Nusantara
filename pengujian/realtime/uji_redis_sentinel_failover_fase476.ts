/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 476 — uji failover primary-replica Redis dengan tiga Sentinel nyata.
 * Memerlukan redis-server (termasuk mode Sentinel) dan paket redis@5.
 */
import assert from 'node:assert/strict';
import { spawn, type ChildProcess } from 'node:child_process';
import { mkdtemp, mkdir, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { setTimeout as jeda } from 'node:timers/promises';
import { createClient } from '@redis/client';
import { LeaseKepemilikanRuangRedis } from '../../src/realtime/websocket/websocketRoomOwnershipLeaseRedis';

const base=Number(process.env.NUSANTARA_REDIS_SENTINEL_BASE_PORT??16476);
if(!Number.isSafeInteger(base)||base<1024||base>60000)throw new RangeError('Port dasar Redis Sentinel tidak valid.');
const primaryPort=base,replicaPort=base+1,sentinelPorts=[base+4,base+5,base+6];
const root=await mkdtemp(join(tmpdir(),'nusantara-redis-sentinel-v476-'));
const children:ChildProcess[]=[];
const sentinelProcesses:ChildProcess[]=[];
const processOutput:string[]=[];
const checks:string[]=[];
function start(bin:string,args:string[]):ChildProcess{
 const child=spawn(bin,args,{stdio:['ignore','pipe','pipe']});
 child.on('error',error=>processOutput.push(`${bin} spawn error: ${error.message}`));
 for(const stream of [child.stdout,child.stderr])stream?.on('data',(chunk:Buffer)=>{
  processOutput.push(...chunk.toString('utf8').split(/\r?\n/).filter(Boolean));
  if(processOutput.length>300)processOutput.splice(0,processOutput.length-300);
 });
 children.push(child);return child;
}
async function stop(child:ChildProcess):Promise<void>{
 if(child.exitCode!==null||child.signalCode!==null)return;
 await new Promise<void>(resolve=>{
  const timer=setTimeout(()=>{child.kill('SIGKILL');resolve();},4000);
  child.once('exit',()=>{clearTimeout(timer);resolve();});child.kill('SIGTERM');
 });
}
async function crash(child:ChildProcess):Promise<void>{
 if(child.exitCode!==null||child.signalCode!==null)return;
 await new Promise<void>(resolve=>{child.once('exit',()=>resolve());child.kill('SIGKILL');});
}
async function waitFor<T>(fn:()=>Promise<T|null>,ok:(v:T)=>boolean,label:string,ms=30000):Promise<T>{
 const startAt=Date.now();
 while(Date.now()-startAt<ms){try{const v=await fn();if(v!==null&&ok(v))return v;}catch{}await jeda(200);}
 throw new Error(`Timeout: ${label}`);
}
const clientAt=(port:number)=>createClient({url:`redis://127.0.0.1:${port}`,socket:{connectTimeout:1500,reconnectStrategy:(retries:number)=>Math.min(100+retries*100,1000)}});
async function sentinelMaster(port:number):Promise<number|null>{
 const c=clientAt(port);
 c.on('error',(error:Error)=>{
  processOutput.push(`Sentinel client ${port} error: ${error.message}`);
  if(processOutput.length>300)processOutput.splice(0,processOutput.length-300);
 });
 try{
  await c.connect();
  const pong=await c.ping();
  const raw=await c.sendCommand(['SENTINEL','get-master-addr-by-name','nusantara-main']);
  processOutput.push(`Sentinel query port=${port} ping=${pong} response=${JSON.stringify(raw)}`);
  if(processOutput.length>300)processOutput.splice(0,processOutput.length-300);
  if(!Array.isArray(raw)||raw.length<2)return null;
  const p=Number(raw[1]);return Number.isSafeInteger(p)?p:null;
 }catch(error){
  processOutput.push(`Sentinel query port=${port} failed: ${error instanceof Error?error.stack??error.message:String(error)}`);
  if(processOutput.length>300)processOutput.splice(0,processOutput.length-300);
  return null;
 }finally{if(c.isOpen)await c.quit().catch(()=>{});}
}
try{
 const primaryDir=join(root,'primary'),replicaDir=join(root,'replica');
 const sentinelDirs=sentinelPorts.map((_,i)=>join(root,`sentinel-${i}`));
 await Promise.all([mkdir(primaryDir),mkdir(replicaDir),...sentinelDirs.map(d=>mkdir(d))]);
 const primary=start('redis-server',['--bind','127.0.0.1','--port',String(primaryPort),'--protected-mode','yes','--dir',primaryDir,'--appendonly','yes','--appendfsync','always','--save','']);
 start('redis-server',['--bind','127.0.0.1','--port',String(replicaPort),'--protected-mode','yes','--dir',replicaDir,'--replicaof','127.0.0.1',String(primaryPort),'--appendonly','yes','--appendfsync','always','--save','']);
 for(let i=0;i<3;i++){
  const conf=[
   `port ${sentinelPorts[i]}`,'bind 127.0.0.1','protected-mode yes',`dir ${sentinelDirs[i]}`,
   `sentinel monitor nusantara-main 127.0.0.1 ${primaryPort} 2`,
   'sentinel down-after-milliseconds nusantara-main 1200',
   'sentinel failover-timeout nusantara-main 15000',
   'sentinel parallel-syncs nusantara-main 1',''
  ].join('\n');
  const path=join(sentinelDirs[i],'sentinel.conf');await writeFile(path,conf);
  sentinelProcesses.push(start('redis-server',[path,'--sentinel']));
 }
 const client=clientAt(primaryPort);client.on('error',()=>{});await client.connect();
 await waitFor(async()=>await client.ping()==='PONG'?true:null,Boolean,'Redis primary ready');
 await waitFor(async()=>String(await client.sendCommand(['INFO','replication'])),s=>/connected_slaves:1/.test(s),'replica connected');
 try {
  await waitFor(async()=>await sentinelMaster(sentinelPorts[0]),p=>p===primaryPort,'Sentinel detects initial primary');
 } catch(error) {
  const states=sentinelProcesses.map((child,index)=>({port:sentinelPorts[index],pid:child.pid,exitCode:child.exitCode,signalCode:child.signalCode}));
  throw new Error(`Sentinel initial-primary discovery failed. states=${JSON.stringify(states)}; output=\\n${processOutput.slice(-120).join('\\n')}; cause=${error instanceof Error?error.message:String(error)}`);
 }
 checks.push('primary, replica, and three Sentinel processes ready');

 const lease=new LeaseKepemilikanRuangRedis({jalankanRedis:args=>client.sendCommand([...args]),awalanKunci:'nusantara:phase476',ttlMs:30000});
 const token=await lease.ambil('ruang:failover','node-sebelum-failover');
 assert.ok(token,'lease awal harus diperoleh');
 const ack=Number(await client.sendCommand(['WAIT','1','5000']));
 assert.ok(ack>=1,'replica harus mengakui seluruh penulisan sebelum WAIT');
 checks.push('lease dan fencing write telah diakui replica');

 await crash(primary);
 const promoted=await waitFor(async()=>{
  for(const p of sentinelPorts){try{const master=await sentinelMaster(p);if(master)return master;}catch{}}
  return null;
 },p=>p===replicaPort,'replica promoted to primary');
 assert.equal(promoted,replicaPort);
 const consensus=await waitFor(async()=>{
  const values=await Promise.all(sentinelPorts.map(p=>sentinelMaster(p).catch(()=>null)));
  return values.every(v=>v===replicaPort)?values:null;
 },v=>v!==null,'all Sentinel agree on promoted primary');
 assert.ok(consensus);
 checks.push('primary failure and Sentinel quorum promotion completed');

 const promotedClient=clientAt(replicaPort);promotedClient.on('error',()=>{});await promotedClient.connect();
 await waitFor(async()=>await promotedClient.ping()==='PONG'?true:null,Boolean,'promoted primary ready');
 const promotedLease=new LeaseKepemilikanRuangRedis({jalankanRedis:args=>promotedClient.sendCommand([...args]),awalanKunci:'nusantara:phase476',ttlMs:30000});
 assert.equal(await promotedLease.masihPemilik(token),true,'lease direplikasi harus tetap dikenali');
 assert.equal(await promotedLease.ambil('ruang:failover','node-pengganti'),null,'worker kedua tidak boleh mengambil lease aktif');
 checks.push('lease dan single-owner guard bertahan setelah failover');

 assert.equal(await promotedLease.lepas(token),true);
 const next=await promotedLease.ambil('ruang:failover','node-pengganti');
 assert.ok(next);
 assert.ok(next.fencingToken>token.fencingToken,'fencing counter harus berlanjut setelah promosi replica');
 checks.push('fencing counter berlanjut setelah promosi');
 assert.equal(await promotedLease.lepas(next),true);
 await promotedClient.quit();
 console.log(`Fase 476: ${checks.length} pemeriksaan failover Redis Sentinel lulus: ${checks.join('; ')}.`);
}finally{
 for(const child of [...children].reverse())await stop(child).catch(()=>{});
 await rm(root,{recursive:true,force:true});
}
