/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 458 — registry Redis untuk node realtime dan sinkronisasi drain.
 */
import type { NodeRealtimeTerdaftar } from './websocketNodeRouting';
import type { StatusKesehatanNodeRealtime } from './websocketNodeHealth';
export interface NodeRealtimeTersimpan extends NodeRealtimeTerdaftar { drainOtomatis:boolean; alasanDrainOtomatis:string|null; diperbaruiPada:number; }
export interface KlienRedisRegistryNode { eval(script:string, options:{keys:string[];arguments:string[]}):Promise<unknown>; }
export interface PenyimpanRegistryNodeRealtime { perbaruiHeartbeat(node:Omit<NodeRealtimeTerdaftar,'drainManual'|'heartbeatPada'>,sekarang:number,ttlMs:number):Promise<void>; perbaruiKesehatan(idNode:string,status:StatusKesehatanNodeRealtime,sekarang:number):Promise<void>; aturDrainManual(idNode:string,drain:boolean,sekarang:number):Promise<void>; ambilSemua(sekarang:number):Promise<NodeRealtimeTersimpan[]>; }
const validasiId=(id:string)=>{if(typeof id!=='string'||!/^[a-zA-Z0-9._-]{1,128}$/.test(id))throw new TypeError('ID node tidak valid.');};
const validasiWaktu=(n:number)=>{if(!Number.isSafeInteger(n)||n<0)throw new RangeError('Waktu tidak valid.');};
const LUA_TULIS=`-- NUSANTARA_NODE_REGISTRY_WRITE_V458
local old=redis.call('HGET',KEYS[1],ARGV[1]); local item={drainManual=false,drainOtomatis=false,alasanDrainOtomatis=cjson.null}; if old then item=cjson.decode(old) end
local patch=cjson.decode(ARGV[2]); for k,v in pairs(patch) do item[k]=v end
redis.call('HSET',KEYS[1],ARGV[1],cjson.encode(item)); if ARGV[3]~='' then redis.call('ZADD',KEYS[2],ARGV[3],ARGV[1]) end; return 1`;
const LUA_BACA=`-- NUSANTARA_NODE_REGISTRY_READ_V458
local rows=redis.call('HGETALL',KEYS[1]); local now=tonumber(ARGV[1]); local result={}
for i=1,#rows,2 do local expiry=redis.call('ZSCORE',KEYS[2],rows[i]); if expiry and tonumber(expiry)>now then table.insert(result,rows[i+1]) else redis.call('HDEL',KEYS[1],rows[i]); redis.call('ZREM',KEYS[2],rows[i]) end end; return result`;
export class PenyimpanRegistryNodeRealtimeRedis implements PenyimpanRegistryNodeRealtime {
 private readonly dataKey:string; private readonly expiryKey:string;
 constructor(private readonly redis:KlienRedisRegistryNode,awalan='nusantara:realtime:registry:{nodes}:v1'){
  if(!redis||typeof redis.eval!=='function')throw new TypeError('Klien Redis wajib menyediakan eval().');
  if(!/^[a-zA-Z0-9:_-]{1,100}:\{[a-zA-Z0-9_-]{1,40}\}:v1$/.test(awalan))throw new TypeError('Awalan Redis harus memakai hash-tag cluster dan versi v1.');
  this.dataKey=awalan+':data';this.expiryKey=awalan+':lease';
 }
 private async tulis(id:string,patch:Record<string,unknown>,expiry=''){validasiId(id);await this.redis.eval(LUA_TULIS,{keys:[this.dataKey,this.expiryKey],arguments:[id,JSON.stringify(patch),expiry]});}
 public async perbaruiHeartbeat(node:Omit<NodeRealtimeTerdaftar,'drainManual'|'heartbeatPada'>,sekarang:number,ttlMs:number):Promise<void>{
  validasiId(node?.idNode);validasiWaktu(sekarang);if(typeof node.alamat!=='string'||!node.alamat||node.alamat.length>2048)throw new TypeError('Alamat node tidak valid.');
  if(!Number.isSafeInteger(ttlMs)||ttlMs<1000||ttlMs>86400000)throw new RangeError('TTL harus 1 detik sampai 24 jam.');
  if(!['memulai','sehat','terdegradasi','tidak-sehat','berhenti'].includes(node.status))throw new TypeError('Status kesehatan tidak valid.');
  if(!Number.isSafeInteger(node.koneksiAktif)||node.koneksiAktif<0)throw new RangeError('Jumlah koneksi tidak valid.');
  await this.tulis(node.idNode,{idNode:node.idNode,alamat:node.alamat,status:node.status,heartbeatPada:sekarang,koneksiAktif:node.koneksiAktif,diperbaruiPada:sekarang},String(sekarang+ttlMs));
 }
 public async perbaruiKesehatan(idNode:string,status:StatusKesehatanNodeRealtime,sekarang:number):Promise<void>{validasiWaktu(sekarang);if(!['memulai','sehat','terdegradasi','tidak-sehat','berhenti'].includes(status))throw new TypeError('Status kesehatan tidak valid.');const otomatis=status==='tidak-sehat'||status==='berhenti';await this.tulis(idNode,{status,drainOtomatis:otomatis,alasanDrainOtomatis:otomatis?status:null,diperbaruiPada:sekarang});}
 public async aturDrainManual(idNode:string,drain:boolean,sekarang:number):Promise<void>{validasiWaktu(sekarang);if(typeof drain!=='boolean')throw new TypeError('Status drain manual harus boolean.');await this.tulis(idNode,{drainManual:drain,diperbaruiPada:sekarang});}
 public async ambilSemua(sekarang:number):Promise<NodeRealtimeTersimpan[]>{validasiWaktu(sekarang);const hasil=await this.redis.eval(LUA_BACA,{keys:[this.dataKey,this.expiryKey],arguments:[String(sekarang)]});if(!Array.isArray(hasil))throw new Error('Respons registry Redis tidak valid.');return hasil.map(raw=>{if(typeof raw!=='string')throw new Error('Data registry Redis harus berupa teks.');const node=JSON.parse(raw) as NodeRealtimeTersimpan;validasiId(node.idNode);if(typeof node.drainManual!=='boolean'||typeof node.drainOtomatis!=='boolean'||!Number.isSafeInteger(node.heartbeatPada)||!Number.isSafeInteger(node.koneksiAktif)||node.koneksiAktif<0||!Number.isSafeInteger(node.diperbaruiPada))throw new Error('Rekaman registry Redis tidak lengkap atau rusak.');return node;});}
}
