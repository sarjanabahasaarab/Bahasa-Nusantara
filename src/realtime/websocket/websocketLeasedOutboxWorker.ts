/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 470 — worker outbox dengan lease dan fencing.
 */
import { LeaseKepemilikanRuangRedis, type TokenKepemilikanRuang } from './websocketRoomOwnershipLeaseRedis';
import { RelayOutboxRealtimeRedis } from './websocketRedisOutboxRelay';

export interface OpsiWorkerOutboxBerlease {
 lease:LeaseKepemilikanRuangRedis;
 buatRelay(ruang:string,konsumen:string):RelayOutboxRealtimeRedis;
 jeda?:(ms:number,signal:AbortSignal)=>Promise<void>;
 /** Adapter tujuan harus menerapkan token secara atomik sebelum side effect yang dilindungi. */
 validasiFencing?:(token:TokenKepemilikanRuang)=>Promise<boolean>;
 saatStatus?:(s:{ruang:string;status:'mengambil'|'aktif'|'kehilangan-lease'|'berhenti'|'gagal';fencingToken?:number;alasan?:string})=>void;
 jedaIdleMs?:number;
}
type Aktif={controller:AbortController;token:TokenKepemilikanRuang;janji:Promise<void>};
const jedaDefault=(ms:number,signal:AbortSignal)=>new Promise<void>((resolve,reject)=>{
 if(signal.aborted){reject(new Error('Dihentikan'));return;}
 const timer=setTimeout(()=>{signal.removeEventListener('abort',batal);resolve();},ms);
 const batal=()=>{clearTimeout(timer);reject(new Error('Dihentikan'));};
 signal.addEventListener('abort',batal,{once:true});
});
export class WorkerOutboxBerleaseRealtime {
 private readonly aktif=new Map<string,Aktif>();
 private readonly idle:number;
 constructor(private readonly opsi:OpsiWorkerOutboxBerlease){
  if(!opsi?.lease||typeof opsi.buatRelay!=='function')throw new TypeError('Lease dan factory relay wajib tersedia.');
  this.idle=opsi.jedaIdleMs??100;
  if(!Number.isSafeInteger(this.idle)||this.idle<10||this.idle>30_000)throw new RangeError('Jeda idle harus 10–30.000 ms.');
 }
 private status(ruang:string,status:'mengambil'|'aktif'|'kehilangan-lease'|'berhenti'|'gagal',token?:TokenKepemilikanRuang,alasan?:string){
  try{this.opsi.saatStatus?.({ruang,status,fencingToken:token?.fencingToken,alasan});}catch{/* observabilitas terisolasi */}
 }
 async mulai(ruang:string,pemilik:string):Promise<boolean>{
  if(this.aktif.has(ruang))return false;
  this.status(ruang,'mengambil');
  const token=await this.opsi.lease.ambil(ruang,pemilik);
  if(!token)return false;
  const controller=new AbortController();
  const janji=this.jalankan(ruang,pemilik,token,controller.signal).finally(()=>{
   this.aktif.delete(ruang);this.status(ruang,'berhenti',token);
  });
  this.aktif.set(ruang,{controller,token,janji});
  return true;
 }
 private async jalankan(ruang:string,pemilik:string,token:TokenKepemilikanRuang,signal:AbortSignal):Promise<void>{
  let relay:RelayOutboxRealtimeRedis;
  try{
   relay=this.opsi.buatRelay(ruang,pemilik);
   await relay.siapkan();
   if(!await this.opsi.lease.masihPemilik(token))throw new Error('Lease hilang saat inisialisasi.');
   this.status(ruang,'aktif',token);
  }catch(e){this.status(ruang,'gagal',token,String(e));await this.opsi.lease.lepas(token).catch(()=>false);throw e;}
  const heartbeat=async()=>{
   const interval=Math.max(250,Math.floor(token.kedaluwarsaDalamMs/3));
   while(!signal.aborted){
    try{await (this.opsi.jeda??jedaDefault)(interval,signal);}catch{break;}
    if(signal.aborted)break;
    try{
     if(!await this.opsi.lease.perbarui(token)){this.status(ruang,'kehilangan-lease',token,'Perpanjangan ditolak');return false;}
    }catch(e){this.status(ruang,'kehilangan-lease',token,String(e));return false;}
   }
   return true;
  };
  const proses=async()=>{
   while(!signal.aborted){
    try{
     if(!await this.opsi.lease.masihPemilik(token)){this.status(ruang,'kehilangan-lease',token,'Token tidak lagi aktif');return;}
     if(this.opsi.validasiFencing&&!await this.opsi.validasiFencing(token)){this.status(ruang,'kehilangan-lease',token,'Validasi fencing tujuan ditolak');return;}
     const hasil=await relay.prosesBatch();
     if(hasil.gagal>0)this.status(ruang,'gagal',token,`${hasil.gagal} pesan gagal; akan dicoba kembali`);
     if(hasil.diambil===0)await (this.opsi.jeda??jedaDefault)(this.idle,signal);
    }catch(e){
     if(signal.aborted)break;
     this.status(ruang,'gagal',token,String(e));
     try{await (this.opsi.jeda??jedaDefault)(Math.min(5000,this.idle*5),signal);}catch{break;}
    }
   }
  };
  const hp=heartbeat(),pp=proses();
  const kehilangan=await hp;
  if(!kehilangan)signal.throwIfAborted?.();
  if(!signal.aborted) {
   // Kehilangan lease: hentikan loop proses. Abort juga membatalkan jeda worker.
   (this.aktif.get(ruang)?.controller??new AbortController()).abort();
  }
  await pp;
  if(signal.aborted)await this.opsi.lease.lepas(token).catch(()=>false);
 }
 async berhenti(ruang:string):Promise<boolean>{
  const w=this.aktif.get(ruang);if(!w)return false;
  w.controller.abort();await w.janji;return true;
 }
 async berhentiSemua():Promise<void>{await Promise.all([...this.aktif.keys()].map(r=>this.berhenti(r)));}
 daftar():Array<{ruang:string;pemilik:string;fencingToken:number}>{return [...this.aktif.values()].map(x=>({ruang:x.token.ruang,pemilik:x.token.pemilik,fencingToken:x.token.fencingToken}));}
}
