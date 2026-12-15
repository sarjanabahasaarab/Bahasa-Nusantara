/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 459. */
import assert from 'node:assert/strict';
import {PenyimpanRegistryNodeRealtimeRedis,type KlienRedisRegistryNode} from '../../src/realtime/websocket/websocketNodeRegistryRedis';
import {PengendaliGatewayNodeRealtime,pasangPengendaliGatewayNodeRealtime} from '../../src/realtime/websocket/websocketGatewayNodeRegistry';
class RedisPalsu implements KlienRedisRegistryNode{h=new Map<string,string>();z=new Map<string,number>();async eval(s:string,o:{keys:string[];arguments:string[]}):Promise<unknown>{if(s.includes('NUSANTARA_NODE_REGISTRY_WRITE_V458')){const [id,raw,exp]=o.arguments;const old=this.h.has(id)?JSON.parse(this.h.get(id)!):{drainManual:false,drainOtomatis:false,alasanDrainOtomatis:null};this.h.set(id,JSON.stringify({...old,...JSON.parse(raw)}));if(exp)this.z.set(id,Number(exp));return 1;}if(s.includes('NUSANTARA_NODE_REGISTRY_READ_V458')){const now=Number(o.arguments[0]);const rows:string[]=[];for(const [id,raw]of this.h){if((this.z.get(id)??0)>now)rows.push(raw);else{this.h.delete(id);this.z.delete(id);}}return rows;}throw Error('Skrip tidak dikenal');}}
let now=10000;const registry=new PenyimpanRegistryNodeRealtimeRedis(new RedisPalsu());
const gateway=new PengendaliGatewayNodeRealtime({idNode:'node-a',registry,ttlHeartbeatMs:5000,sekarang:()=>now});
await gateway.kirimHeartbeat({alamat:'wss://node-a.invalid',koneksiAktif:2,status:'sehat'});
assert.equal(await gateway.pemeriksaPenerimaanKoneksi(),true);
const config=pasangPengendaliGatewayNodeRealtime({},gateway);assert.equal(await config.pemeriksaPenerimaanKoneksi?.(),true);
await gateway.aturDrainOperator(true);assert.equal(await gateway.pemeriksaPenerimaanKoneksi(),false,'drain operator menolak handshake baru');
await gateway.perbaruiKesehatan('tidak-sehat');assert.equal((await registry.ambilSemua(now))[0].drainManual,true);
await gateway.perbaruiKesehatan('sehat');assert.equal(await gateway.pemeriksaPenerimaanKoneksi(),false,'pemulihan tidak membatalkan drain manual');
await gateway.aturDrainOperator(false);assert.equal(await gateway.pemeriksaPenerimaanKoneksi(),true);
now+=6000;assert.equal(await gateway.pemeriksaPenerimaanKoneksi(),false,'heartbeat kedaluwarsa fail-closed');
await assert.rejects(()=>gateway.pilihTujuanKoneksiBaru(),/Tidak ada node/);
console.log('Fase 459: 8 pemeriksaan integrasi gateway lulus.');