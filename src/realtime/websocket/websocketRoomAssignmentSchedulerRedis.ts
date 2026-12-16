/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 471 — penjadwal ruang WebSocket lintas-node berbasis rendezvous hashing.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';
import type { PenyimpanRegistryNodeRealtime, NodeRealtimeTersimpan } from './websocketNodeRegistryRedis';

export interface WorkerRuangCluster {
  mulai(ruang:string,pemilik:string):Promise<boolean>;
  berhenti(ruang:string):Promise<boolean>;
  daftar():Array<{ruang:string;pemilik:string;fencingToken:number}>;
}
export interface OpsiPenjadwalRuangCluster {
  idNodeLokal:string;
  registry:Pick<PenyimpanRegistryNodeRealtime,'ambilSemua'>;
  worker:WorkerRuangCluster;
  daftarRuang:()=>Promise<readonly string[]>;
  ttlHeartbeatMs:number;
  intervalRekonsiliasiMs?:number;
  sekarang?:()=>number;
  tidur?:(ms:number,signal:AbortSignal)=>Promise<void>;
  saatPenempatan?:(hasil:{ruang:string;nodeTujuan:string|null;aksi:'mulai'|'hentikan'|'tetap'|'tidak-tersedia';alasan?:string})=>void;
}
export interface PenempatanRuangCluster { ruang:string;idNode:string;alamat:string;skor:string; }
const jeda=(ms:number,signal:AbortSignal)=>new Promise<void>((resolve,reject)=>{
 if(signal.aborted){reject(new Error('Penjadwal dihentikan'));return;}
 const timer=setTimeout(()=>{signal.removeEventListener('abort',batal);resolve();},ms);
 const batal=()=>{clearTimeout(timer);reject(new Error('Penjadwal dihentikan'));};
 signal.addEventListener('abort',batal,{once:true});
});
const validasiRuang=(ruang:string)=>{if(typeof ruang!=='string'||!ruang.trim()||ruang!==ruang.trim()||ruang.length>128||/[\x00-\x1f\x7f]/.test(ruang))throw new TypeError('Nama ruang tidak valid.');};
const skor=(ruang:string,idNode:string)=>sha256Hex(ruang+'\0'+idNode);

/**
 * Rendezvous hashing mempertahankan penempatan ruang saat daftar node berubah:
 * hanya ruang yang pemenangnya berubah yang perlu dipindahkan. Scheduler hanya
 * memulai worker pada node lokal; lease Redis tetap menjadi otoritas eksklusif.
 */
export class PenjadwalRuangClusterRealtime {
 private readonly sekarang:()=>number;
 private readonly tidur:(ms:number,signal:AbortSignal)=>Promise<void>;
 private readonly interval:number;
 private readonly dimulai=new Set<string>();
 private controller?:AbortController;
 private loop?:Promise<void>;
 private rekonsiliasi?:Promise<PenempatanRuangCluster[]>;
 constructor(private readonly opsi:OpsiPenjadwalRuangCluster){
  if(!opsi||!/^[a-zA-Z0-9._-]{1,128}$/.test(opsi.idNodeLokal)||!opsi.registry||typeof opsi.registry.ambilSemua!=='function'||!opsi.worker||typeof opsi.worker.mulai!=='function'||typeof opsi.worker.berhenti!=='function'||typeof opsi.worker.daftar!=='function'||typeof opsi.daftarRuang!=='function')throw new TypeError('Identitas node, registry, worker, dan sumber ruang wajib tersedia.');
  if(!Number.isSafeInteger(opsi.ttlHeartbeatMs)||opsi.ttlHeartbeatMs<1000||opsi.ttlHeartbeatMs>86400000)throw new RangeError('TTL heartbeat tidak valid.');
  this.interval=opsi.intervalRekonsiliasiMs??2000;
  if(!Number.isSafeInteger(this.interval)||this.interval<250||this.interval>60000)throw new RangeError('Interval rekonsiliasi harus 250–60.000 ms.');
  this.sekarang=opsi.sekarang??Date.now;this.tidur=opsi.tidur??jeda;
 }
 private status(hasil:{ruang:string;nodeTujuan:string|null;aksi:'mulai'|'hentikan'|'tetap'|'tidak-tersedia';alasan?:string}){try{this.opsi.saatPenempatan?.(hasil);}catch{/* callback observabilitas terisolasi */}}
 private nodeSehat(nodes:NodeRealtimeTersimpan[],now:number){
  return nodes.filter(n=>n.status==='sehat'&&!n.drainManual&&!n.drainOtomatis&&Number.isSafeInteger(n.heartbeatPada)&&n.heartbeatPada<=now&&now-n.heartbeatPada<=this.opsi.ttlHeartbeatMs&&typeof n.alamat==='string'&&!!n.alamat);
 }
 private pilih(ruang:string,nodes:NodeRealtimeTersimpan[]):NodeRealtimeTersimpan|undefined{
  return [...nodes].sort((a,b)=>skor(ruang,b.idNode).localeCompare(skor(ruang,a.idNode))||a.idNode.localeCompare(b.idNode))[0];
 }
 public async rekonsiliasiSekali():Promise<PenempatanRuangCluster[]>{
  if(this.rekonsiliasi)return this.rekonsiliasi;
  const pekerjaan=this.lakukanRekonsiliasi();
  this.rekonsiliasi=pekerjaan;
  try{return await pekerjaan;}finally{if(this.rekonsiliasi===pekerjaan)this.rekonsiliasi=undefined;}
 }
 private async lakukanRekonsiliasi():Promise<PenempatanRuangCluster[]>{
  const now=this.sekarang();
  const [semuaNode,ruangRaw]=await Promise.all([this.opsi.registry.ambilSemua(now),this.opsi.daftarRuang()]);
  if(!Array.isArray(semuaNode)||!Array.isArray(ruangRaw))throw new TypeError('Data registry atau daftar ruang tidak valid.');
  const rooms=[...new Set(ruangRaw.map(r=>{validasiRuang(r);return r;}))].sort();
  const nodes=this.nodeSehat(semuaNode,now);
  const desired=new Map<string,NodeRealtimeTersimpan>();
  for(const room of rooms){const target=this.pilih(room,nodes);if(target)desired.set(room,target);}
  const aktif=new Set(this.opsi.worker.daftar().map(w=>w.ruang));
  for(const room of [...this.dimulai]){
   const target=desired.get(room);
   if(!target||target.idNode!==this.opsi.idNodeLokal||!rooms.includes(room)){
    await this.opsi.worker.berhenti(room);this.dimulai.delete(room);
    this.status({ruang:room,nodeTujuan:target?.idNode??null,aksi:'hentikan',alasan:target?'penempatan berpindah':'tidak ada node sehat/ruang dihapus'});
   }
  }
  const hasil:PenempatanRuangCluster[]=[];
  for(const room of rooms){
   const target=desired.get(room);
   if(!target){this.status({ruang:room,nodeTujuan:null,aksi:'tidak-tersedia',alasan:'Tidak ada node sehat'});continue;}
   const penempatan={ruang:room,idNode:target.idNode,alamat:target.alamat,skor:skor(room,target.idNode)};
   hasil.push(penempatan);
   if(target.idNode!==this.opsi.idNodeLokal){this.status({ruang:room,nodeTujuan:target.idNode,aksi:'tetap'});continue;}
   if(aktif.has(room)){this.dimulai.add(room);this.status({ruang:room,nodeTujuan:target.idNode,aksi:'tetap'});continue;}
   const sukses=await this.opsi.worker.mulai(room,this.opsi.idNodeLokal);
   if(sukses)this.dimulai.add(room);
   this.status({ruang:room,nodeTujuan:target.idNode,aksi:sukses?'mulai':'tetap',alasan:sukses?undefined:'Lease belum tersedia; akan dicoba pada siklus berikutnya'});
  }
  return hasil;
 }
 public mulai():boolean{
  if(this.loop)return false;
  this.controller=new AbortController();const signal=this.controller.signal;
  this.loop=(async()=>{while(!signal.aborted){try{await this.rekonsiliasiSekali();}catch(e){this.status({ruang:'*',nodeTujuan:null,aksi:'tidak-tersedia',alasan:String(e)});}try{await this.tidur(this.interval,signal);}catch{break;}}})();
  return true;
 }
 public async berhenti():Promise<void>{
  this.controller?.abort();await this.loop;this.loop=undefined;this.controller=undefined;
  for(const room of [...this.dimulai]){await this.opsi.worker.berhenti(room);this.dimulai.delete(room);}
 }
 public statusLokal(){return {berjalan:!!this.loop,ruangDikelola:[...this.dimulai].sort()};}
}
