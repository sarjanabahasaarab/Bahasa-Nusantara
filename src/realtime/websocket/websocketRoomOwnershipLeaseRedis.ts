/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 469 — lease kepemilikan ruang dengan fencing token Redis.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';

export type EksekutorLeaseRuangRedis=(argumen:readonly string[])=>Promise<unknown>;
export interface OpsiLeaseKepemilikanRuangRedis{
 jalankanRedis:EksekutorLeaseRuangRedis;
 awalanKunci?:string;
 ttlMs?:number;
}
export interface TokenKepemilikanRuang{ruang:string;pemilik:string;fencingToken:number;kedaluwarsaDalamMs:number;}
const LUA_AMBIL=`-- NUSANTARA_ROOM_LEASE_ACQUIRE_V469
local raw=redis.call('GET',KEYS[1])
if raw then
 local ok,lease=pcall(cjson.decode,raw)
 if not ok then return { -1, 'CORRUPT' } end
 if lease.pemilik~=ARGV[1] then return { 0, tostring(lease.fencingToken or 0) } end
 redis.call('PEXPIRE',KEYS[1],ARGV[2])
 return { 1, tostring(lease.fencingToken), ARGV[2] }
end
local token=redis.call('INCR',KEYS[2])
local lease={pemilik=ARGV[1],fencingToken=token}
redis.call('SET',KEYS[1],cjson.encode(lease),'PX',ARGV[2])
return { 1, tostring(token), ARGV[2] }`;
const LUA_PERBARUI=`-- NUSANTARA_ROOM_LEASE_RENEW_V469
local raw=redis.call('GET',KEYS[1]); if not raw then return 0 end
local ok,lease=pcall(cjson.decode,raw); if not ok then return -1 end
if lease.pemilik~=ARGV[1] or tostring(lease.fencingToken)~=ARGV[2] then return 0 end
redis.call('PEXPIRE',KEYS[1],ARGV[3]); return 1`;
const LUA_PERIKSA=`-- NUSANTARA_ROOM_LEASE_CHECK_V469
local raw=redis.call('GET',KEYS[1]); if not raw then return 0 end
local ok,lease=pcall(cjson.decode,raw); if not ok then return -1 end
if lease.pemilik==ARGV[1] and tostring(lease.fencingToken)==ARGV[2] then return 1 end
return 0`;
const LUA_LEPAS=`-- NUSANTARA_ROOM_LEASE_RELEASE_V469
local raw=redis.call('GET',KEYS[1]); if not raw then return 0 end
local ok,lease=pcall(cjson.decode,raw); if not ok then return -1 end
if lease.pemilik~=ARGV[1] or tostring(lease.fencingToken)~=ARGV[2] then return 0 end
redis.call('DEL',KEYS[1]); return 1`;
const teks=(v:unknown):string|null=>typeof v==='string'?v:v instanceof Uint8Array?new TextDecoder().decode(v):null;
const angka=(v:unknown):number=>{if(typeof v==='number'&&Number.isSafeInteger(v))return v;const s=teks(v);if(s!==null&&/^-?\d+$/.test(s))return Number(s);throw new Error('Respons lease Redis tidak valid.');};
export class LeaseKepemilikanRuangRedis{
 private readonly awalan:string;private readonly ttl:number;
 constructor(private readonly opsi:OpsiLeaseKepemilikanRuangRedis){
  if(typeof opsi?.jalankanRedis!=='function')throw new TypeError('Eksekutor Redis wajib tersedia.');
  this.awalan=opsi.awalanKunci??'nusantara:realtime:ownership';
  if(!/^[a-zA-Z0-9:_-]{1,80}$/.test(this.awalan))throw new TypeError('Awalan kunci lease tidak valid.');
  this.ttl=opsi.ttlMs??15_000;
  if(!Number.isSafeInteger(this.ttl)||this.ttl<1000||this.ttl>300_000)throw new RangeError('TTL lease harus 1.000–300.000 ms.');
 }
 private kunci(ruang:string):string[]{
  this.validasiRuang(ruang);const tag=sha256Hex(ruang);
  return [`${this.awalan}:{${tag}}:lease`,`${this.awalan}:{${tag}}:fence`];
 }
 private validasiRuang(ruang:string){if(typeof ruang!=='string'||!ruang.trim()||ruang!==ruang.trim()||ruang.length>128||/[\x00-\x1f\x7f]/.test(ruang))throw new TypeError('Nama ruang tidak valid.');}
 private validasiPemilik(pemilik:string){if(typeof pemilik!=='string'||!/^[a-zA-Z0-9._:-]{1,128}$/.test(pemilik))throw new TypeError('ID pemilik worker tidak valid.');}
 private async eval(script:string,keys:string[],args:string[]){return this.opsi.jalankanRedis(['EVAL',script,String(keys.length),...keys,...args]);}
 async ambil(ruang:string,pemilik:string):Promise<TokenKepemilikanRuang|null>{
  this.validasiPemilik(pemilik);const [lease,fence]=this.kunci(ruang);
  const raw=await this.eval(LUA_AMBIL,[lease,fence],[pemilik,String(this.ttl)]);
  if(!Array.isArray(raw)||raw.length<2)throw new Error('Respons akuisisi lease tidak valid.');
  const status=angka(raw[0]);if(status===0)return null;if(status!==1)throw new Error('Data lease Redis rusak.');
  const fencingToken=angka(raw[1]);if(fencingToken<1)throw new Error('Fencing token tidak valid.');
  return {ruang,pemilik,fencingToken,kedaluwarsaDalamMs:this.ttl};
 }
 async perbarui(token:TokenKepemilikanRuang):Promise<boolean>{
  this.validasiToken(token);const [lease]=this.kunci(token.ruang);
  return angka(await this.eval(LUA_PERBARUI,[lease],[token.pemilik,String(token.fencingToken),String(this.ttl)]))===1;
 }
 async masihPemilik(token:TokenKepemilikanRuang):Promise<boolean>{
  this.validasiToken(token);const [lease]=this.kunci(token.ruang);
  return angka(await this.eval(LUA_PERIKSA,[lease],[token.pemilik,String(token.fencingToken)]))===1;
 }
 async lepas(token:TokenKepemilikanRuang):Promise<boolean>{
  this.validasiToken(token);const [lease]=this.kunci(token.ruang);
  return angka(await this.eval(LUA_LEPAS,[lease],[token.pemilik,String(token.fencingToken)]))===1;
 }
 private validasiToken(t:TokenKepemilikanRuang){
  if(!t||typeof t!=='object')throw new TypeError('Token kepemilikan wajib tersedia.');
  this.validasiRuang(t.ruang);this.validasiPemilik(t.pemilik);
  if(!Number.isSafeInteger(t.fencingToken)||t.fencingToken<1)throw new TypeError('Fencing token tidak valid.');
 }
}
