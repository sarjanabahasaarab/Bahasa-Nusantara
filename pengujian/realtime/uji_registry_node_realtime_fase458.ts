/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 458. */
import assert from 'node:assert/strict';
import {PenyimpanRegistryNodeRealtimeRedis,type KlienRedisRegistryNode} from '../../src/realtime/websocket/websocketNodeRegistryRedis';
class RedisPalsu implements KlienRedisRegistryNode { readonly hash=new Map<string,string>(); readonly lease=new Map<string,number>();
 async eval(script:string,options:{keys:string[];arguments:string[]}):Promise<unknown>{
  if(script.includes('NUSANTARA_NODE_REGISTRY_WRITE_V458')){const [id,raw,expiry]=options.arguments;const old=this.hash.has(id)?JSON.parse(this.hash.get(id)!):{};this.hash.set(id,JSON.stringify({...old,...JSON.parse(raw)}));if(expiry)this.lease.set(id,Number(expiry));return 1;}
  if(script.includes('NUSANTARA_NODE_REGISTRY_READ_V458')){const now=Number(options.arguments[0]);const rows:string[]=[];for(const [id,raw] of this.hash){if((this.lease.get(id)??0)>now)rows.push(raw);else{this.hash.delete(id);this.lease.delete(id);}}return rows;}throw new Error('Skrip registry tidak dikenal');}
}
const store=new PenyimpanRegistryNodeRealtimeRedis(new RedisPalsu());
const node={idNode:'node-a',alamat:'wss://node-a.invalid',status:'sehat' as const,koneksiAktif:3};
await store.perbaruiHeartbeat(node,1000,5000);await store.aturDrainManual('node-a',true,1100);await store.perbaruiKesehatan('node-a','tidak-sehat',1200);
let rows=await store.ambilSemua(1300);assert.equal(rows.length,1);assert.equal(rows[0].drainManual,true);assert.equal(rows[0].drainOtomatis,true);assert.equal(rows[0].alasanDrainOtomatis,'tidak-sehat');
await store.perbaruiKesehatan('node-a','sehat',1400);rows=await store.ambilSemua(1500);assert.equal(rows[0].drainManual,true);assert.equal(rows[0].drainOtomatis,false);
await store.aturDrainManual('node-a',false,1600);assert.equal((await store.ambilSemua(1700))[0].drainManual,false);
assert.equal((await store.ambilSemua(7000)).length,0);await assert.rejects(()=>store.aturDrainManual('node:unsafe',true,1),/ID node/);
await assert.rejects(()=>store.perbaruiHeartbeat({...node,koneksiAktif:-1},1,1000),/Jumlah koneksi/);
console.log('Fase 458: 8 pemeriksaan registry Redis lulus.');