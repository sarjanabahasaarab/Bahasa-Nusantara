/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 478 — kotak masuk idempoten Redis untuk deduplikasi pesan lintas worker.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';

export type EksekutorKotakMasukRedis = (argumen: readonly string[]) => Promise<unknown>;
export type StatusKlaimPesanRealtime = 'diklaim' | 'sedang_diproses' | 'selesai';

export interface OpsiKotakMasukRealtimeRedis {
  jalankanRedis: EksekutorKotakMasukRedis;
  awalanKunci?: string;
  /** Lama penyimpanan status pesan, 1 detik sampai 30 hari. */
  retensiMs?: number;
}

const LUA_KLAIM = `
-- NUSANTARA_REALTIME_INBOX_CLAIM_V478
local raw=redis.call('HGET',KEYS[1],ARGV[1])
local nowParts=redis.call('TIME')
local now=tonumber(nowParts[1])*1000+math.floor(tonumber(nowParts[2])/1000)
if raw then
  local ok,item=pcall(cjson.decode,raw)
  if ok and item.status=='selesai' then return {'selesai'} end
  if ok and item.status=='diproses' and tonumber(item.sampai or 0)>now then
    return {'sedang_diproses'}
  end
end
local item={status='diproses',token=ARGV[2],sampai=now+tonumber(ARGV[3])}
redis.call('HSET',KEYS[1],ARGV[1],cjson.encode(item))
redis.call('PEXPIRE',KEYS[1],ARGV[4])
return {'diklaim'}
`;

const LUA_SELESAI = `
-- NUSANTARA_REALTIME_INBOX_COMPLETE_V478
local raw=redis.call('HGET',KEYS[1],ARGV[1])
if not raw then return 0 end
local ok,item=pcall(cjson.decode,raw)
if not ok or item.status~='diproses' or item.token~=ARGV[2] then return 0 end
local nowParts=redis.call('TIME')
local now=tonumber(nowParts[1])*1000+math.floor(tonumber(nowParts[2])/1000)
if tonumber(item.sampai or 0)<=now then return 0 end
redis.call('HSET',KEYS[1],ARGV[1],cjson.encode({status='selesai',selesaiPada=now}))
redis.call('PEXPIRE',KEYS[1],ARGV[3])
return 1
`;

const LUA_LEPAS = `
-- NUSANTARA_REALTIME_INBOX_RELEASE_V478
local raw=redis.call('HGET',KEYS[1],ARGV[1])
if not raw then return 0 end
local ok,item=pcall(cjson.decode,raw)
if not ok or item.status~='diproses' or item.token~=ARGV[2] then return 0 end
redis.call('HDEL',KEYS[1],ARGV[1])
return 1
`;

const teks=(v:unknown):string|null=>typeof v==='string'?v:v instanceof Uint8Array?new TextDecoder().decode(v):null;
const validasi=(v:unknown,nama:string,maks=128):asserts v is string=>{
 if(typeof v!=='string'||!v.trim()||v!==v.trim()||v.length>maks||/[\\x00-\\x1f\\x7f]/.test(v))throw new TypeError(`${nama} tidak valid.`);
};

/**
 * Ledger inbox Redis atomik per ruang. Token harus unik untuk setiap percobaan
 * worker; gunakan ID acak kriptografis atau token fencing dari koordinator.
 */
export class KotakMasukIdempotenRealtimeRedis {
 private readonly awalan:string;
 private readonly retensi:number;
 constructor(private readonly opsi:OpsiKotakMasukRealtimeRedis){
  if(typeof opsi?.jalankanRedis!=='function')throw new TypeError('jalankanRedis wajib disediakan.');
  this.awalan=opsi.awalanKunci??'nusantara:realtime:inbox';
  if(!/^[a-zA-Z0-9:_-]{1,80}$/.test(this.awalan))throw new TypeError('Awalan kunci inbox tidak valid.');
  this.retensi=opsi.retensiMs??86_400_000;
  if(!Number.isSafeInteger(this.retensi)||this.retensi<1000||this.retensi>2_592_000_000)throw new RangeError('Retensi inbox harus 1 detik–30 hari.');
 }
 private kunci(ruang:string):string{
  validasi(ruang,'Ruang');
  return `${this.awalan}:{${sha256Hex(ruang)}}:pesan`;
 }
 /** Klaim atomik; pesan selesai atau sedang dipegang worker lain tidak diklaim. */
 async klaim(input:{ruang:string;id:string;token:string;leaseMs?:number}):Promise<StatusKlaimPesanRealtime>{
  validasi(input?.id,'ID pesan');validasi(input?.token,'Token worker');
  const lease=input.leaseMs??30_000;
  if(!Number.isSafeInteger(lease)||lease<100||lease>300_000)throw new RangeError('Lease pesan harus 100–300000 ms.');
  const raw=await this.opsi.jalankanRedis(['EVAL',LUA_KLAIM,'1',this.kunci(input.ruang),input.id,input.token,String(lease),String(this.retensi)]);
  const hasil=Array.isArray(raw)?teks(raw[0]):teks(raw);
  if(hasil!=='diklaim'&&hasil!=='sedang_diproses'&&hasil!=='selesai')throw new Error('Respons klaim inbox Redis tidak valid.');
  return hasil;
 }
 /** Menyelesaikan hanya klaim aktif milik token worker yang sama. */
 async tandaiSelesai(input:{ruang:string;id:string;token:string}):Promise<boolean>{
  validasi(input?.id,'ID pesan');validasi(input?.token,'Token worker');
  const raw=await this.opsi.jalankanRedis(['EVAL',LUA_SELESAI,'1',this.kunci(input.ruang),input.id,input.token,String(this.retensi)]);
  return Number(raw)===1;
 }
 /** Melepas klaim gagal hanya jika token masih dimiliki pemanggil. */
 async lepas(input:{ruang:string;id:string;token:string}):Promise<boolean>{
  validasi(input?.id,'ID pesan');validasi(input?.token,'Token worker');
  const raw=await this.opsi.jalankanRedis(['EVAL',LUA_LEPAS,'1',this.kunci(input.ruang),input.id,input.token]);
  return Number(raw)===1;
 }
}
