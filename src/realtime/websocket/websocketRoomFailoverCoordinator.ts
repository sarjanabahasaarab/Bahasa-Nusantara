/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 472 — koordinasi failover worker ruang dengan masa tunggu dan lease fencing.
 */
import type { PenyimpanRegistryNodeRealtime, NodeRealtimeTersimpan } from './websocketNodeRegistryRedis';
import type { PenempatanRuangCluster, WorkerRuangCluster } from './websocketRoomAssignmentSchedulerRedis';

export interface OpsiPengendaliFailoverRuang {
 idNodeLokal:string;
 registry:Pick<PenyimpanRegistryNodeRealtime,'ambilSemua'>;
 worker:WorkerRuangCluster;
 ambilPenempatan:()=>Promise<readonly PenempatanRuangCluster[]>;
 ttlHeartbeatMs:number;
 jedaFailoverMs?:number;
 intervalMs?:number;
 sekarang?:()=>number;
 tidur?:(ms:number,signal:AbortSignal)=>Promise<void>;
 saatFailover?:(e:{ruang:string;asal:string|null;tujuan:string;status:'menunggu'|'mengambil-alih'|'berhasil'|'ditolak-lease'|'dibatalkan'|'gagal';alasan?:string})=>void;
}
type Peristiwa=Parameters<NonNullable<OpsiPengendaliFailoverRuang['saatFailover']>>[0];
const tidurDefault=(ms:number,signal:AbortSignal)=>new Promise<void>((resolve,reject)=>{
 if(signal.aborted){reject(new Error('Failover dihentikan'));return;}
 const timer=setTimeout(()=>{signal.removeEventListener('abort',batal);resolve();},ms);
 const batal=()=>{clearTimeout(timer);reject(new Error('Failover dihentikan'));};
 signal.addEventListener('abort',batal,{once:true});
});
/**
 * Menunggu grace period hanya ketika pemilik sebelumnya benar-benar tidak sehat/
 * heartbeat kedaluwarsa. Pengambilalihan tidak pernah menghapus lease lama:
 * worker.mulai harus memperoleh lease Redis baru secara atomik dan fencing token.
 */
export class PengendaliFailoverRuangRealtime {
 private readonly sekarang:()=>number;
 private readonly tidur:(ms:number,signal:AbortSignal)=>Promise<void>;
 private readonly jeda:number;
 private readonly interval:number;
 private readonly pemilikTerakhir=new Map<string,string>();
 private readonly mulaiGangguan=new Map<string,number>();
 private controller?:AbortController;
 private loop?:Promise<void>;
 private sedang?:Promise<void>;
 constructor(private readonly opsi:OpsiPengendaliFailoverRuang){
  if(!opsi||!/^[a-zA-Z0-9._-]{1,128}$/.test(opsi.idNodeLokal)||!opsi.registry||typeof opsi.registry.ambilSemua!=='function'||!opsi.worker||typeof opsi.worker.mulai!=='function'||typeof opsi.worker.berhenti!=='function'||typeof opsi.worker.daftar!=='function'||typeof opsi.ambilPenempatan!=='function')throw new TypeError('Konfigurasi failover tidak lengkap.');
  if(!Number.isSafeInteger(opsi.ttlHeartbeatMs)||opsi.ttlHeartbeatMs<1000||opsi.ttlHeartbeatMs>86400000)throw new RangeError('TTL heartbeat tidak valid.');
  this.jeda=opsi.jedaFailoverMs??3000;this.interval=opsi.intervalMs??1000;
  if(!Number.isSafeInteger(this.jeda)||this.jeda<0||this.jeda>300000)throw new RangeError('Jeda failover harus 0–300.000 ms.');
  if(!Number.isSafeInteger(this.interval)||this.interval<250||this.interval>60000)throw new RangeError('Interval harus 250–60.000 ms.');
  this.sekarang=opsi.sekarang??Date.now;this.tidur=opsi.tidur??tidurDefault;
 }
 private emit(e:Peristiwa){try{this.opsi.saatFailover?.(e);}catch{/* callback observabilitas tidak boleh merusak failover */}}
 private sehat(node:NodeRealtimeTersimpan|undefined,now:number){
  return !!node&&node.status==='sehat'&&!node.drainManual&&!node.drainOtomatis&&Number.isSafeInteger(node.heartbeatPada)&&node.heartbeatPada<=now&&now-node.heartbeatPada<=this.opsi.ttlHeartbeatMs;
 }
 public async rekonsiliasiSekali():Promise<void>{
  if(this.sedang)return this.sedang;
  const job=this.lakukanRekonsiliasi();this.sedang=job;
  try{await job;}finally{if(this.sedang===job)this.sedang=undefined;}
 }
 private async lakukanRekonsiliasi():Promise<void>{
  const now=this.sekarang();
  const [penempatanRaw,nodesRaw]=await Promise.all([this.opsi.ambilPenempatan(),this.opsi.registry.ambilSemua(now)]);
  if(!Array.isArray(penempatanRaw)||!Array.isArray(nodesRaw))throw new TypeError('Data penempatan atau registry tidak valid.');
  const nodes=new Map(nodesRaw.map(n=>[n.idNode,n]));
  const penempatan=new Map<string,PenempatanRuangCluster>();
  for(const p of penempatanRaw){
   if(!p||typeof p.ruang!=='string'||!p.ruang||typeof p.idNode!=='string'||!p.idNode)throw new TypeError('Penempatan ruang tidak valid.');
   penempatan.set(p.ruang,p);
  }
  const aktif=new Set(this.opsi.worker.daftar().map(w=>w.ruang));
  for(const [room,owner] of this.pemilikTerakhir){
   if(!penempatan.has(room)){this.pemilikTerakhir.delete(room);this.mulaiGangguan.delete(room);}
   else if(owner===this.opsi.idNodeLokal&&!aktif.has(room)&&penempatan.get(room)?.idNode!==this.opsi.idNodeLokal){this.pemilikTerakhir.delete(room);this.mulaiGangguan.delete(room);}
  }
  for(const p of penempatan.values()){
   const room=p.ruang,target=p.idNode;
   if(target!==this.opsi.idNodeLokal){
    this.mulaiGangguan.delete(room);
    this.pemilikTerakhir.set(room,target);
    continue;
   }
   if(aktif.has(room)){this.pemilikTerakhir.set(room,this.opsi.idNodeLokal);this.mulaiGangguan.delete(room);continue;}
   const sebelumnya=this.pemilikTerakhir.get(room);
   const nodeLama=sebelumnya?nodes.get(sebelumnya):undefined;
   const kegagalanTerverifikasi=!!sebelumnya&&sebelumnya!==this.opsi.idNodeLokal&&!this.sehat(nodeLama,now);
   if(kegagalanTerverifikasi){
    const sejak=this.mulaiGangguan.get(room)??now;
    this.mulaiGangguan.set(room,sejak);
    const sisa=this.jeda-(now-sejak);
    if(sisa>0){this.emit({ruang:room,asal:sebelumnya,tujuan:target,status:'menunggu',alasan:'Menunggu grace period setelah heartbeat pemilik lama kedaluwarsa'});continue;}
   }
   this.emit({ruang:room,asal:sebelumnya??null,tujuan:target,status:'mengambil-alih',alasan:kegagalanTerverifikasi?'Grace period selesai; mencoba lease Redis':'Penempatan awal pada node lokal'});
   try{
    const sukses=await this.opsi.worker.mulai(room,this.opsi.idNodeLokal);
    if(sukses){this.pemilikTerakhir.set(room,this.opsi.idNodeLokal);this.mulaiGangguan.delete(room);this.emit({ruang:room,asal:sebelumnya??null,tujuan:target,status:'berhasil',alasan:'Lease Redis berhasil diperoleh; fencing token baru diterbitkan'});}
    else this.emit({ruang:room,asal:sebelumnya??null,tujuan:target,status:'ditolak-lease',alasan:'Lease masih dimiliki worker lain atau belum kedaluwarsa; coba lagi pada siklus berikutnya'});
   }catch(e){this.emit({ruang:room,asal:sebelumnya??null,tujuan:target,status:'gagal',alasan:String(e)});}
  }
 }
 public mulai():boolean{
  if(this.loop)return false;
  this.controller=new AbortController();const signal=this.controller.signal;
  this.loop=(async()=>{while(!signal.aborted){try{await this.rekonsiliasiSekali();}catch(e){this.emit({ruang:'*',asal:null,tujuan:this.opsi.idNodeLokal,status:'gagal',alasan:String(e)});}try{await this.tidur(this.interval,signal);}catch{break;}}})();
  return true;
 }
 public async berhenti():Promise<void>{
  this.controller?.abort();await this.loop;this.loop=undefined;this.controller=undefined;
  this.mulaiGangguan.clear();
 }
 public status(){return {berjalan:!!this.loop,menunggu:[...this.mulaiGangguan.keys()].sort(),pemilik:[...this.pemilikTerakhir.entries()].sort(([a],[b])=>a.localeCompare(b))};}
}
