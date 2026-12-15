/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 473 — state cursor klien untuk pemulihan subscription setelah failover.
 */
import type { KonteksSinkronisasiHandoffWebSocket } from './websocketHandoffReconnectClient';

export interface HasilPemulihanRuangKlien { ruang:string; cursorAkhir:number; }
export type PulihkanRuangKlien = (input:{ruang:string;setelahUrutan:number;idNodeTujuan:string})=>Promise<HasilPemulihanRuangKlien>;
const validasiRuang=(ruang:string)=>{
 if(typeof ruang!=='string')throw new TypeError('Nama ruang harus berupa teks.');
 const hasil=ruang.trim().toLowerCase();
 if(!hasil||hasil.length>100||/[\x00-\x1f\x7f]/.test(hasil))throw new TypeError('Nama ruang tidak valid.');
 return hasil;
};
const validasiCursor=(cursor:number)=>{
 if(!Number.isSafeInteger(cursor)||cursor<0)throw new RangeError('Cursor harus bilangan bulat aman nonnegatif.');
};

/**
 * Menyimpan cursor terakhir yang benar-benar diakui aplikasi. Pemulihan dilakukan
 * secara staged: cursor baru diterapkan sekaligus hanya setelah seluruh ruang
 * berhasil sinkron pada node tujuan. Kegagalan tidak menggeser cursor lokal.
 */
export class PelacakPemulihanKlienWebSocket {
 private readonly cursor=new Map<string,number>();
 private generasi=0;
 private sedangPulih=false;
 constructor(private readonly batasRuang=100){
  if(!Number.isSafeInteger(batasRuang)||batasRuang<1||batasRuang>100)throw new RangeError('Batas ruang harus 1–100.');
 }
 public ikuti(ruangInput:string,cursorAwal=0):void{
  const ruang=validasiRuang(ruangInput);validasiCursor(cursorAwal);
  if(!this.cursor.has(ruang)&&this.cursor.size>=this.batasRuang)throw new RangeError('Batas jumlah ruang tercapai.');
  if(!this.cursor.has(ruang))this.cursor.set(ruang,cursorAwal);
  this.generasi++;
 }
 public tinggalkan(ruangInput:string):boolean{
  const ruang=validasiRuang(ruangInput);const hasil=this.cursor.delete(ruang);
  if(hasil)this.generasi++;return hasil;
 }
 /** Hanya memajukan cursor setelah pesan/snapshot diterapkan dan diakui aplikasi. */
 public akui(ruangInput:string,urutan:number):void{
  const ruang=validasiRuang(ruangInput);validasiCursor(urutan);
  const lama=this.cursor.get(ruang);
  if(lama===undefined)throw new Error('Klien belum mengikuti ruang tersebut.');
  if(urutan<lama)throw new RangeError('Cursor pengakuan tidak boleh mundur.');
  if(urutan>lama+1)throw new Error('Cursor pengakuan melompati urutan pesan.');
  if(urutan!==lama){this.cursor.set(ruang,urutan);this.generasi++;}
 }
 public ambilKonteks():KonteksSinkronisasiHandoffWebSocket{
  const cursor=[...this.cursor.values()];
  return {ruang:[...this.cursor.keys()].sort(),urutanTerakhirDiakui:cursor.length?Math.min(...cursor):0};
 }
 public ambilCursorRuang():Record<string,number>{
  return Object.fromEntries([...this.cursor.entries()].sort(([a],[b])=>a.localeCompare(b)));
 }
 public async pulihkan(input:{idNodeTujuan:string;pulihkanRuang:PulihkanRuangKlien}):Promise<boolean>{
  if(!input||!/^[a-zA-Z0-9._-]{1,128}$/.test(input.idNodeTujuan)||typeof input.pulihkanRuang!=='function')throw new TypeError('Node tujuan dan pemulih ruang wajib tersedia.');
  if(this.sedangPulih)return false;
  this.sedangPulih=true;
  const generasiAwal=this.generasi;
  const awal=[...this.cursor.entries()].sort(([a],[b])=>a.localeCompare(b));
  try{
   const hasil=await Promise.all(awal.map(async([ruang,setelahUrutan])=>{
    const pulih=await input.pulihkanRuang({ruang,setelahUrutan,idNodeTujuan:input.idNodeTujuan});
    if(!pulih||pulih.ruang!==ruang)throw new Error('Respons pemulihan ruang tidak cocok.');
    validasiCursor(pulih.cursorAkhir);
    if(pulih.cursorAkhir<setelahUrutan)throw new Error('Cursor hasil pemulihan mundur.');
    return [ruang,pulih.cursorAkhir] as const;
   }));
   if(this.generasi!==generasiAwal)return false;
   for(const [ruang,cursor] of hasil)this.cursor.set(ruang,cursor);
   if(hasil.length)this.generasi++;
   return true;
  }catch{return false;}
  finally{this.sedangPulih=false;}
 }
 public status(){return {jumlahRuang:this.cursor.size,sedangPulih:this.sedangPulih,cursor:this.ambilCursorRuang()};}
}
