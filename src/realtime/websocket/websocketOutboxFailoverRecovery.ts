/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 477 — supervisor siklus worker outbox untuk pemulihan koneksi/failover.
 *
 * Setiap siklus wajib membangun ulang adapter Redis/relay dan mengambil lease
 * baru. Siklus selesai (atau gagal) ketika koneksi/otoritas lama tidak lagi aman.
 */
export interface SiklusWorkerOutboxFailover {
 /** Berjalan sampai siklus perlu didaur ulang atau sinyal berhenti diterima. */
 mulai(signal:AbortSignal):Promise<void>;
 /** Menghentikan worker dan melepas resource milik generasi ini. Idempoten. */
 berhenti():Promise<void>;
}
export type StatusPemulihanWorkerOutbox =
 |'menyambungkan'|'aktif'|'memulihkan'|'berhenti'|'gagal';
export interface OpsiPemulihWorkerOutbox {
 /** Harus membuat client, relay, dan worker baru untuk setiap generasi. */
 buatSiklus(generasi:number):Promise<SiklusWorkerOutboxFailover>|SiklusWorkerOutboxFailover;
 jedaAwalMs?:number;
 jedaMaksimumMs?:number;
 jeda?:(ms:number,signal:AbortSignal)=>Promise<void>;
 saatStatus?:(status:{status:StatusPemulihanWorkerOutbox;generasi:number;percobaan:number;alasan?:string})=>void;
}
const tunggu=(ms:number,signal:AbortSignal)=>new Promise<void>((resolve,reject)=>{
 if(signal.aborted){reject(new Error('Dihentikan'));return;}
 const timer=setTimeout(()=>{signal.removeEventListener('abort',batal);resolve();},ms);
 const batal=()=>{clearTimeout(timer);reject(new Error('Dihentikan'));};
 signal.addEventListener('abort',batal,{once:true});
});
/**
 * Orkestrator tidak pernah menjalankan dua siklus bersamaan. Ketika siklus
 * Redis putus, siklus lama dibersihkan sebelum factory dipanggil kembali.
 */
export class PemulihWorkerOutboxFailoverRealtime {
 private readonly awal:number;
 private readonly maksimum:number;
 private berjalan=false;
 constructor(private readonly opsi:OpsiPemulihWorkerOutbox){
  if(typeof opsi?.buatSiklus!=='function')throw new TypeError('Factory siklus worker wajib tersedia.');
  this.awal=opsi.jedaAwalMs??250;this.maksimum=opsi.jedaMaksimumMs??10_000;
  if(!Number.isSafeInteger(this.awal)||this.awal<10||this.awal>60_000)throw new RangeError('Jeda awal harus 10–60.000 ms.');
  if(!Number.isSafeInteger(this.maksimum)||this.maksimum<this.awal||this.maksimum>300_000)throw new RangeError('Jeda maksimum tidak valid.');
 }
 private status(status:StatusPemulihanWorkerOutbox,generasi:number,percobaan:number,alasan?:string){
  try{this.opsi.saatStatus?.({status,generasi,percobaan,alasan});}catch{/* callback observabilitas tidak boleh menghentikan worker */}
 }
 async jalankan(signal:AbortSignal):Promise<void>{
  if(this.berjalan)throw new Error('Supervisor worker sudah berjalan.');
  if(signal.aborted)return;
  this.berjalan=true;
  let generasi=0,percobaan=0;
  try{
   while(!signal.aborted){
    generasi++;
    let siklus:SiklusWorkerOutboxFailover|undefined;
    let alasan:string|undefined;
    this.status('menyambungkan',generasi,percobaan);
    try{
     siklus=await this.opsi.buatSiklus(generasi);
     if(!siklus||typeof siklus.mulai!=='function'||typeof siklus.berhenti!=='function')throw new TypeError('Factory menghasilkan siklus worker tidak valid.');
     if(signal.aborted)break;
     this.status('aktif',generasi,percobaan);
     await siklus.mulai(signal);
    }catch(error){alasan=error instanceof Error?error.message:String(error);}
    finally{
     if(siklus)try{await siklus.berhenti();}catch(error){alasan=alasan??(error instanceof Error?error.message:String(error));}
    }
    if(signal.aborted)break;
    percobaan++;
    this.status('memulihkan',generasi,percobaan,alasan??'Siklus selesai; membuat worker dan koneksi baru.');
    const delay=Math.min(this.maksimum,this.awal*2**Math.min(percobaan-1,20));
    try{await (this.opsi.jeda?this.opsi.jeda(delay,signal):tunggu(delay,signal));}
    catch{break;}
   }
  }finally{
   this.berjalan=false;this.status('berhenti',generasi,percobaan);
  }
 }
}
