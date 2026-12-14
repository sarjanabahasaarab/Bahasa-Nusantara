/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 467 — relay outbox Redis Streams dengan semantik at-least-once.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';
import type { PesanReplayRealtime } from './websocketMessageReplayRedis';
import type { BusRuangRealtimeRedis } from './websocketRedisRoomBus';

export type EksekutorOutboxRedis = (argumen: readonly string[]) => Promise<unknown>;
export interface OpsiRelayOutboxRedis {
  jalankanRedis: EksekutorOutboxRedis;
  bus: Pick<BusRuangRealtimeRedis, 'terbitkan'>;
  awalanKunci?: string;
  grup?: string;
  konsumen: string;
  /** Relay per ruang agar stream dan jurnal berada dalam Redis Cluster slot yang sama. */
  ruang: string;
  batch?: number;
  idleKlaimMs?: number;
}
type Entri = { id: string; pesan: PesanReplayRealtime };
const teks=(v:unknown):string|null=>typeof v==='string'?v:v instanceof Uint8Array?new TextDecoder().decode(v):null;
const daftar=(v:unknown):unknown[]=>Array.isArray(v)?v:[];
const pasangan=(v:unknown):Record<string,string>=>{
 const a=daftar(v);const hasil:Record<string,string>={};
 for(let i=0;i+1<a.length;i+=2){const k=teks(a[i]),val=teks(a[i+1]);if(k!==null&&val!==null)hasil[k]=val;}
 return hasil;
};
const ekstrak=(raw:unknown):Entri[]=>{
 const streams=daftar(raw);const hasil:Entri[]=[];
 for(const stream of streams){
  const bagian=daftar(stream);if(bagian.length<2)continue;
  for(const row of daftar(bagian[1])){
   const r=daftar(row);if(r.length<2)continue;
   const id=teks(r[0]),fields=pasangan(r[1]),isi=fields.pesan;
   if(!id||!isi)continue;
   try{
    const pesan=JSON.parse(isi) as PesanReplayRealtime;
    if(typeof pesan.id==='string'&&typeof pesan.ruang==='string'&&Number.isSafeInteger(pesan.urutan)&&pesan.urutan>0)hasil.push({id,pesan});
   }catch{/* entri rusak ditahan untuk inspeksi; jangan ack */}
  }
 }
 return hasil;
};

/**
 * Relay menggunakan Redis Streams consumer group. Pesan di-ACK hanya setelah
 * publish Pub/Sub berhasil. Crash setelah publish sebelum ACK dapat mengulang
 * notifikasi; penerima wajib deduplikasi berdasarkan (ruang, urutan/id).
 */
export class RelayOutboxRealtimeRedis {
 private readonly stream:string;private readonly grup:string;private readonly batch:number;private readonly idle:number;
 constructor(private readonly opsi:OpsiRelayOutboxRedis){
  if(typeof opsi?.jalankanRedis!=='function'||typeof opsi?.bus?.terbitkan!=='function')throw new TypeError('Eksekutor Redis dan bus pesan wajib tersedia.');
  if(typeof opsi.konsumen!=='string'||!/^[a-zA-Z0-9._-]{1,128}$/.test(opsi.konsumen))throw new TypeError('Nama konsumen tidak valid.');
  const awalan=opsi.awalanKunci??'nusantara:realtime:replay';
  if(!/^[a-zA-Z0-9:_-]{1,80}$/.test(awalan))throw new TypeError('Awalan outbox tidak valid.');
  if(typeof opsi.ruang!=='string'||!opsi.ruang.trim()||opsi.ruang!==opsi.ruang.trim()||opsi.ruang.length>128||/[\\x00-\\x1f\\x7f]/.test(opsi.ruang))throw new TypeError('Ruang relay tidak valid.');
  this.stream=`${awalan}:{${sha256Hex(opsi.ruang)}}:outbox`;
  this.grup=opsi.grup??'nusantara-realtime-v1';
  if(!/^[a-zA-Z0-9._-]{1,128}$/.test(this.grup))throw new TypeError('Nama grup tidak valid.');
  this.batch=opsi.batch??50;this.idle=opsi.idleKlaimMs??30_000;
  if(!Number.isSafeInteger(this.batch)||this.batch<1||this.batch>500)throw new RangeError('Batch harus 1–500.');
  if(!Number.isSafeInteger(this.idle)||this.idle<1000)throw new RangeError('Idle klaim minimal 1000 ms.');
 }
 /** Inisialisasi sekali saat bootstrap; BUSYGROUP berarti grup sudah tersedia. */
 async siapkan():Promise<void>{
  try{await this.opsi.jalankanRedis(['XGROUP','CREATE',this.stream,this.grup,'0','MKSTREAM']);}
  catch(galat){if(!String(galat).includes('BUSYGROUP'))throw galat;}
 }
 private async klaim():Promise<Entri[]>{
  const raw=await this.opsi.jalankanRedis(['XAUTOCLAIM',this.stream,this.grup,this.opsi.konsumen,String(this.idle),'0-0','COUNT',String(this.batch)]);
  const parts=daftar(raw);return ekstrak([ [this.stream,parts[1]??[]] ]);
 }
 private async baru():Promise<Entri[]>{
  const raw=await this.opsi.jalankanRedis(['XREADGROUP','GROUP',this.grup,this.opsi.konsumen,'COUNT',String(this.batch),'STREAMS',this.stream,'>']);
  return ekstrak(raw);
 }
 async prosesBatch():Promise<{diambil:number;terbit:number;gagal:number}>{
  const entri=[...await this.klaim(),...await this.baru()];
  let terbit=0,gagal=0;
  for(const e of entri){
   try{
    await this.opsi.bus.terbitkan(e.pesan);
    await this.opsi.jalankanRedis(['XACK',this.stream,this.grup,e.id]);
    terbit++;
   }catch{gagal++;/* jangan ACK; pesan tetap pending untuk retry/reclaim */}
  }
  return {diambil:entri.length,terbit,gagal};
 }
}
