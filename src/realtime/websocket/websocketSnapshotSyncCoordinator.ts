/** @license SPDX-License-Identifier: Apache-2.0 — Fase 464/465. */
import type { PesanReplayRealtime, HasilReplayPesanRealtime } from './websocketMessageReplayRedis';
export interface PesanSinkronisasiRealtime<T=unknown> extends PesanReplayRealtime<T> {}
export interface SnapshotRuangRealtime<S=unknown>{ruang:string;urutan:number;data:S}
export interface LanggananSinkronisasiRealtime<T=unknown>{urutanBatas:number;tutup():void|Promise<void>}
export interface KeluaranSinkronisasiRealtime<T=unknown,S=unknown>{
 kirimSnapshot(input:{ruang:string;snapshot:SnapshotRuangRealtime<S>}):Promise<void>|void;
 kirimPesan(input:{tahap:'replay'|'live';pesan:PesanSinkronisasiRealtime<T>}):Promise<void>|void;
}
export interface OpsiKoordinatorSinkronisasiRealtime<T=unknown,S=unknown> extends KeluaranSinkronisasiRealtime<T,S>{
 otorisasiRuang(input:{prinsipal:unknown;ruang:string}):Promise<boolean>|boolean;
 /** Subscription harus aktif sebelum watermark diambil; event sesudah watermark masuk callback. */
 langgani(input:{ruang:string;terima(pesan:PesanSinkronisasiRealtime<T>):void}):Promise<LanggananSinkronisasiRealtime<T>>;
 replay(input:{ruang:string;setelahUrutan:number;batas:number}):Promise<HasilReplayPesanRealtime<T>>;
 ambilSnapshot(input:{prinsipal:unknown;ruang:string;sampaiUrutan:number}):Promise<SnapshotRuangRealtime<S>>;
 batasReplayPerHalaman?:number;batasPesanPerRuang?:number;
}
export interface PermintaanSinkronisasiRealtime{prinsipal:unknown;ruang:string[];cursor:Record<string,number>}
export interface HasilSinkronisasiRuangRealtime{ruang:string;snapshot:boolean;cursorAkhir:number;jumlahReplay:number;jumlahLiveTertahan:number}
const validCursor=(v:unknown):v is number=>Number.isSafeInteger(v)&&Number(v)>=0;
export class KoordinatorSinkronisasiSnapshotRealtime<T=unknown,S=unknown>{
 private readonly halaman:number;private readonly maksimum:number;
 constructor(private readonly opsi:OpsiKoordinatorSinkronisasiRealtime<T,S>){
  if(!opsi||['otorisasiRuang','langgani','replay','ambilSnapshot','kirimSnapshot','kirimPesan'].some(k=>typeof (opsi as any)[k]!=='function'))throw new TypeError('Adaptor sinkronisasi realtime wajib disediakan.');
  this.halaman=opsi.batasReplayPerHalaman??100;this.maksimum=opsi.batasPesanPerRuang??5000;
  if(!Number.isSafeInteger(this.halaman)||this.halaman<1||this.halaman>500)throw new RangeError('Batas halaman replay harus 1–500.');
  if(!Number.isSafeInteger(this.maksimum)||this.maksimum<1||this.maksimum>50000)throw new RangeError('Batas sinkronisasi harus 1–50000 pesan.');
 }
 async sinkronkan(req:PermintaanSinkronisasiRealtime, keluaran?:KeluaranSinkronisasiRealtime<T,S>):Promise<HasilSinkronisasiRuangRealtime[]>{
  if(!req||req.prinsipal==null||!Array.isArray(req.ruang)||req.ruang.length>100||!req.cursor||typeof req.cursor!=='object'||Array.isArray(req.cursor))throw new TypeError('Permintaan sinkronisasi tidak valid.');
  const kirimSnapshot=keluaran?.kirimSnapshot??this.opsi.kirimSnapshot;
  const kirimPesan=keluaran?.kirimPesan??this.opsi.kirimPesan;
  const rooms=[...new Set(req.ruang.map(r=>typeof r==='string'?r.trim():''))];
  if(rooms.some(r=>!r||r.length>128))throw new TypeError('Nama ruang tidak valid.');
  const output:HasilSinkronisasiRuangRealtime[]=[];
  for(const ruang of rooms){
   if(!await this.opsi.otorisasiRuang({prinsipal:req.prinsipal,ruang}))throw new Error('Akses ruang ditolak: '+ruang);
   const awal=req.cursor[ruang]??0;if(!validCursor(awal))throw new RangeError('Cursor ruang tidak valid: '+ruang);
   const buffer=new Map<number,PesanSinkronisasiRealtime<T>>();let menerima=true,overflow=false,sub:LanggananSinkronisasiRealtime<T>|undefined,ditutup=false;
   try{
    sub=await this.opsi.langgani({ruang,terima:p=>{if(!menerima||!p||p.ruang!==ruang||!validCursor(p.urutan)||p.urutan===0)return;if(!buffer.has(p.urutan)){if(buffer.size>=this.maksimum)overflow=true;else buffer.set(p.urutan,p);}}});
    if(!validCursor(sub.urutanBatas)||sub.urutanBatas<awal)throw new Error('Watermark langganan tidak valid.');
    let cursor=awal,jumlahReplay=0,pakaiSnapshot=false;
    let halaman=await this.opsi.replay({ruang,setelahUrutan:cursor,batas:this.halaman});
    if(halaman.adaGap){
     const snap=await this.opsi.ambilSnapshot({prinsipal:req.prinsipal,ruang,sampaiUrutan:sub.urutanBatas});
     if(snap.ruang!==ruang||!validCursor(snap.urutan)||snap.urutan<awal||snap.urutan>sub.urutanBatas)throw new Error('Snapshot tidak konsisten dengan watermark.');
     await kirimSnapshot({ruang,snapshot:snap});cursor=snap.urutan;pakaiSnapshot=true;
    }else{
     while(cursor<sub.urutanBatas){
      if(halaman.adaGap)throw new Error('Replay menemukan gap; ulangi dengan snapshot.');
      if(!halaman.pesan.length)throw new Error('Replay berhenti sebelum watermark.');
      const cursorSebelum=cursor;
      for(const p of halaman.pesan){if(p.ruang!==ruang||!validCursor(p.urutan)||p.urutan<=cursor)continue;if(p.urutan>sub.urutanBatas)break;if(p.urutan!==cursor+1)throw new Error('Urutan replay tidak berkesinambungan.');await kirimPesan({tahap:'replay',pesan:p});cursor=p.urutan;if(++jumlahReplay>this.maksimum)throw new Error('Batas pesan sinkronisasi terlampaui.');}
      if(cursor<sub.urutanBatas&&cursor===cursorSebelum)throw new Error('Replay tidak memajukan cursor menuju watermark.');
      if(cursor<sub.urutanBatas)halaman=await this.opsi.replay({ruang,setelahUrutan:cursor,batas:this.halaman});
     }
    }
    // Tutup subscription terlebih dahulu agar callback tidak lagi menambah event saat buffer dikuras.
    await sub.tutup();ditutup=true;menerima=false;
    if(overflow)throw new Error('Buffer live melampaui batas sinkronisasi.');
    const tertahan=[...buffer.values()].filter(p=>p.urutan>cursor).sort((a,b)=>a.urutan-b.urutan);let jumlahLiveTertahan=0;
    for(const p of tertahan){if(p.urutan!==cursor+1)throw new Error('Buffer live memiliki celah; sinkronisasi ulang diperlukan.');await kirimPesan({tahap:'live',pesan:p});cursor=p.urutan;if(++jumlahLiveTertahan>this.maksimum)throw new Error('Batas buffer live terlampaui.');}
    output.push({ruang,snapshot:pakaiSnapshot,cursorAkhir:cursor,jumlahReplay,jumlahLiveTertahan});
   }finally{menerima=false;if(sub&&!ditutup)await sub.tutup();}
  }return output;
 }
}