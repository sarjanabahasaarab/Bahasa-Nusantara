/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 468 — lifecycle worker outbox per ruang.
 */
import { RelayOutboxRealtimeRedis } from './websocketRedisOutboxRelay';

export interface OpsiWorkerOutboxRuang {
  buatRelay(ruang:string,konsumen:string):RelayOutboxRealtimeRedis;
  jeda?: (ms:number,signal:AbortSignal)=>Promise<void>;
  saatStatus?: (status:{ruang:string;keadaan:'mulai'|'berjalan'|'jeda'|'berhenti'|'galat';gagalBeruntun:number;terakhir?:{diambil:number;terbit:number;gagal:number}})=>void;
  jedaAwalMs?:number;
  jedaMaksMs?:number;
  batchPerPutaran?:number;
}
type WorkerAktif={controller:AbortController;janji:Promise<void>};
const jedaDefault=(ms:number,signal:AbortSignal)=>new Promise<void>((resolve,reject)=>{
 if(signal.aborted){reject(new Error('Worker dihentikan'));return;}
 const timer=setTimeout(resolve,ms);
 const batal=()=>{clearTimeout(timer);reject(new Error('Worker dihentikan'));};
 signal.addEventListener('abort',batal,{once:true});
});
const tunggu=(ms:number,signal:AbortSignal,jeda:NonNullable<OpsiWorkerOutboxRuang['jeda']>)=>jeda(ms,signal);

export class ManajerWorkerOutboxRealtime {
 private readonly aktif=new Map<string,WorkerAktif>();
 private readonly awal:number;private readonly maks:number;private readonly batch:number;
 constructor(private readonly opsi:OpsiWorkerOutboxRuang){
  if(typeof opsi?.buatRelay!=='function')throw new TypeError('Factory relay wajib tersedia.');
  this.awal=opsi.jedaAwalMs??250;this.maks=opsi.jedaMaksMs??30_000;this.batch=opsi.batchPerPutaran??4;
  if(!Number.isSafeInteger(this.awal)||this.awal<10||!Number.isSafeInteger(this.maks)||this.maks<this.awal||this.maks>300_000)throw new RangeError('Rentang jeda worker tidak valid.');
  if(!Number.isSafeInteger(this.batch)||this.batch<1||this.batch>100)throw new RangeError('Batch per putaran harus 1–100.');
 }
 private status(ruang:string,keadaan:'mulai'|'berjalan'|'jeda'|'berhenti'|'galat',gagalBeruntun:number,terakhir?:{diambil:number;terbit:number;gagal:number}){
  try{this.opsi.saatStatus?.({ruang,keadaan,gagalBeruntun,terakhir});}catch{/* callback observabilitas tidak boleh mematikan worker */}
 }
 mulai(ruangInput:string,konsumen:string):Promise<void>{
  const ruang=ruangInput?.trim();
  if(!ruang||ruang!==ruangInput||ruang.length>128||/[\x00-\x1f\x7f]/.test(ruang))throw new TypeError('Nama ruang worker tidak valid.');
  if(!/^[a-zA-Z0-9._-]{1,128}$/.test(konsumen))throw new TypeError('Nama konsumen worker tidak valid.');
  if(this.aktif.has(ruang))return this.aktif.get(ruang)!.janji;
  const controller=new AbortController();
  const janji=this.jalankan(ruang,konsumen,controller.signal).finally(()=>{
   this.aktif.delete(ruang);this.status(ruang,'berhenti',0);
  });
  this.aktif.set(ruang,{controller,janji});
  return janji;
 }
 private async jalankan(ruang:string,konsumen:string,signal:AbortSignal):Promise<void>{
  const relay=this.opsi.buatRelay(ruang,konsumen);
  let gagalBeruntun=0;
  this.status(ruang,'mulai',0);
  await relay.siapkan();
  while(!signal.aborted){
   try{
    let hasil={diambil:0,terbit:0,gagal:0};
    for(let i=0;i<this.batch&&!signal.aborted;i++){
     const putaran=await relay.prosesBatch();
     hasil={diambil:hasil.diambil+putaran.diambil,terbit:hasil.terbit+putaran.terbit,gagal:hasil.gagal+putaran.gagal};
     if(putaran.diambil===0)break;
    }
    if(signal.aborted)break;
    if(hasil.gagal>0){gagalBeruntun++;this.status(ruang,'galat',gagalBeruntun,hasil);}
    else{gagalBeruntun=0;this.status(ruang,'berjalan',0,hasil);}
    const ms=hasil.diambil>0&&hasil.gagal===0?10:Math.min(this.maks,this.awal*2**Math.min(gagalBeruntun,10));
    this.status(ruang,'jeda',gagalBeruntun,hasil);
    try{await tunggu(ms,signal,this.opsi.jeda??jedaDefault);}catch{if(signal.aborted)break;throw new Error('Jeda worker gagal');}
   }catch(galat){
    if(signal.aborted)break;
    gagalBeruntun++;
    this.status(ruang,'galat',gagalBeruntun);
    const ms=Math.min(this.maks,this.awal*2**Math.min(gagalBeruntun,10));
    try{await tunggu(ms,signal,this.opsi.jeda??jedaDefault);}catch{if(signal.aborted)break;}
   }
  }
 }
 async berhenti(ruang:string):Promise<boolean>{
  const worker=this.aktif.get(ruang);if(!worker)return false;
  worker.controller.abort();await worker.janji;return true;
 }
 async berhentiSemua():Promise<void>{await Promise.all([...this.aktif.keys()].map(ruang=>this.berhenti(ruang)));}
 daftar():string[]{return [...this.aktif.keys()];}
}
