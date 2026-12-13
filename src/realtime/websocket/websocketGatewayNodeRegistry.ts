/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 459 — integrasi registry Redis dengan gateway WebSocket.
 */
import type { KonfigurasiWebSocket } from '../types';
import type { StatusKesehatanNodeRealtime } from './websocketNodeHealth';
import { PengarahKoneksiNodeRealtime, type TujuanKoneksiRealtime } from './websocketNodeRouting';
import type { PenyimpanRegistryNodeRealtime } from './websocketNodeRegistryRedis';
export interface OpsiPengendaliGatewayNodeRealtime { idNode:string; registry:PenyimpanRegistryNodeRealtime; ttlHeartbeatMs:number; ttlPemilihanMs?:number; sekarang?:()=>number; }
/**
 * Satu pengendali untuk gateway: pemeriksaan admission lokal fail-closed,
 * pemilihan tujuan koneksi baru, heartbeat, status kesehatan, dan drain operator.
 * Pasang pemeriksaPenerimaanKoneksi pada KonfigurasiWebSocket setiap instance.
 */
export class PengendaliGatewayNodeRealtime {
 private readonly sekarang:()=>number; private readonly pengarah:PengarahKoneksiNodeRealtime;
 constructor(private readonly opsi:OpsiPengendaliGatewayNodeRealtime){
  if(!opsi?.idNode||!/^[a-zA-Z0-9._-]{1,128}$/.test(opsi.idNode))throw new TypeError('ID node gateway tidak valid.');
  if(!opsi.registry)throw new TypeError('Registry node wajib tersedia.');
  if(!Number.isSafeInteger(opsi.ttlHeartbeatMs)||opsi.ttlHeartbeatMs<1000||opsi.ttlHeartbeatMs>86400000)throw new RangeError('TTL heartbeat tidak valid.');
  this.sekarang=opsi.sekarang||Date.now;
  this.pengarah=new PengarahKoneksiNodeRealtime({ambilNode:async()=>{const rows=await opsi.registry.ambilSemua(this.sekarang());return rows.map(n=>({...n,drainManual:n.drainManual||n.drainOtomatis}));},ttlHeartbeatMs:opsi.ttlPemilihanMs??Math.min(opsi.ttlHeartbeatMs,300000),sekarang:this.sekarang});
 }
 /** Hanya menerima handshake jika record node lokal aktif dan tidak sedang drain. */
 public readonly pemeriksaPenerimaanKoneksi:NonNullable<KonfigurasiWebSocket['pemeriksaPenerimaanKoneksi']>=async()=>{
  try{const rows=await this.opsi.registry.ambilSemua(this.sekarang());const node=rows.find(x=>x.idNode===this.opsi.idNode);
   if(!node||node.status!=='sehat'||node.drainManual||node.drainOtomatis)return false;
   const umur=this.sekarang()-node.heartbeatPada;return umur>=0&&umur<=this.opsi.ttlHeartbeatMs;
  }catch{return false;}
 };
 /** Rekam heartbeat; pembaruan parsial Redis mempertahankan drain operator. */
 public async kirimHeartbeat(data:{alamat:string;koneksiAktif:number;status:StatusKesehatanNodeRealtime}):Promise<void>{
  await this.opsi.registry.perbaruiHeartbeat({idNode:this.opsi.idNode,alamat:data.alamat,status:data.status,koneksiAktif:data.koneksiAktif},this.sekarang(),this.opsi.ttlHeartbeatMs);
 }
 public async perbaruiKesehatan(status:StatusKesehatanNodeRealtime):Promise<void>{await this.opsi.registry.perbaruiKesehatan(this.opsi.idNode,status,this.sekarang());}
 /** Perintah ini harus dipanggil hanya dari endpoint operator yang sudah diautentikasi/diotorisasi. */
 public async aturDrainOperator(drain:boolean):Promise<void>{await this.opsi.registry.aturDrainManual(this.opsi.idNode,drain,this.sekarang());}
 public async pilihTujuanKoneksiBaru():Promise<TujuanKoneksiRealtime>{return this.pengarah.pilihNode();}
}
/** Menghasilkan konfigurasi gateway dengan admission control registry yang fail-closed. */
export function pasangPengendaliGatewayNodeRealtime<T extends KonfigurasiWebSocket>(konfigurasi:T,pengendali:PengendaliGatewayNodeRealtime):T & Pick<KonfigurasiWebSocket,'pemeriksaPenerimaanKoneksi'>{
 if(!konfigurasi||!pengendali)throw new TypeError('Konfigurasi dan pengendali gateway wajib tersedia.');
 return {...konfigurasi,pemeriksaPenerimaanKoneksi:pengendali.pemeriksaPenerimaanKoneksi};
}