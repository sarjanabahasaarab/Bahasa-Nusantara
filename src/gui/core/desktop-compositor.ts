/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 226 - Framework desktop compositor and input routing.
 * Not a kernel display driver or physical input driver.
 */
export interface PersegiLayar { x:number; y:number; lebar:number; tinggi:number }
export interface PeristiwaPointerDesktop { jenis:'tekan'|'lepas'|'gerak'|'masuk'|'keluar'; x:number; y:number; tombol?:number; tombolAktif?:number }
export interface PeristiwaKeyboardDesktop { jenis:'tekan'|'lepas'; kunci:string; ctrl?:boolean; alt?:boolean; shift?:boolean; meta?:boolean }
export interface PermukaanDesktop {
 id:string; batas:PersegiLayar; terlihat?:boolean; selaluDiAtas?:boolean;
 gambar:(damage:readonly PersegiLayar[])=>void|Promise<void>;
 pointer?:(event:PeristiwaPointerDesktop&{lokalX:number;lokalY:number})=>void|Promise<void>;
 keyboard?:(event:PeristiwaKeyboardDesktop)=>void|Promise<void>;
 fokus?:(aktif:boolean)=>void|Promise<void>;
}
export interface SnapshotKompositor { permukaan:readonly PermukaanDesktop[]; damage:readonly PersegiLayar[]; idFokus:string|null }
export class KompositorDesktop {
 private readonly permukaan=new Map<string,PermukaanDesktop>();
 private readonly urutan:string[]=[];
 private readonly damage:PersegiLayar[]=[];
 private idFokus:string|null=null;
 private idTangkapPointer:string|null=null;
 private readonly batasLayar:PersegiLayar;
 constructor(lebarLayar:number,tinggiLayar:number) {
  this.batasLayar={x:0,y:0,lebar:lebarLayar,tinggi:tinggiLayar};
  if(!this.validRect(this.batasLayar)) throw new Error('Ukuran layar tidak sah');
  this.tambahDamage(this.batasLayar);
 }
 public daftarkan(s:PermukaanDesktop):void {
  if(!s.id.trim()) throw new Error('ID permukaan wajib diisi');
  if(this.permukaan.has(s.id)) throw new Error('Permukaan sudah terdaftar: '+s.id);
  if(!this.validRect(s.batas)) throw new Error('Batas permukaan tidak sah');
  this.permukaan.set(s.id,s); this.urutan.push(s.id); this.tambahDamage(s.batas);
 }
 public hapus(id:string):boolean {
  const s=this.permukaan.get(id); if(!s)return false;
  this.tambahDamage(s.batas); this.permukaan.delete(id);
  const i=this.urutan.indexOf(id); if(i>=0)this.urutan.splice(i,1);
  if(this.idTangkapPointer===id)this.idTangkapPointer=null;
  if(this.idFokus===id){this.idFokus=null;void s.fokus?.(false)}
  return true;
 }
 public ubahBatas(id:string,r:PersegiLayar):boolean {
  const s=this.permukaan.get(id); if(!s||!this.validRect(r))return false;
  this.tambahDamage(s.batas); s.batas={...r}; this.tambahDamage(s.batas); return true;
 }
 public tampilkan(id:string,visible:boolean):boolean {
  const s=this.permukaan.get(id); if(!s)return false;
  if((s.terlihat??true)===visible)return true;
  this.tambahDamage(s.batas); s.terlihat=visible;
  if(!visible&&this.idFokus===id)void this.setFokus(null);
  if(!visible&&this.idTangkapPointer===id)this.idTangkapPointer=null;
  return true;
 }
 public naikkan(id:string):boolean {
  const s=this.permukaan.get(id);if(!s)return false;
  const i=this.urutan.indexOf(id);if(i>=0)this.urutan.splice(i,1);
  this.urutan.push(id);this.tambahDamage(s.batas);return true;
 }
 public invalidasi(r:PersegiLayar):void {if(this.validRect(r))this.tambahDamage(r)}
 public ambilDamage():PersegiLayar[]{const out=this.damage.map(r=>({...r}));this.damage.length=0;return out}
 public snapshot():SnapshotKompositor{return {permukaan:this.urutkan(),damage:this.damage.map(r=>({...r})),idFokus:this.idFokus}}
 public async gambarUlang():Promise<void>{
  const damage=this.ambilDamage();if(!damage.length)return;
  for(const s of this.urutkan()){
   if(s.terlihat===false)continue;
   const hits=damage.map(r=>this.irisan(r,s.batas)).filter((r):r is PersegiLayar=>r!==null);
   if(hits.length)await s.gambar(hits);
  }
 }
 public async arahkanPointer(e:PeristiwaPointerDesktop):Promise<string|null>{
  if(!Number.isFinite(e.x)||!Number.isFinite(e.y))return null;
  const s=this.idTangkapPointer?this.permukaan.get(this.idTangkapPointer):
   [...this.urutkan()].reverse().find(v=>v.terlihat!==false&&this.memuat(v.batas,e.x,e.y));
  if(!s||s.terlihat===false)return null;
  if(e.jenis==='tekan'){await this.setFokus(s.id);this.idTangkapPointer=s.id}
  await s.pointer?.({...e,lokalX:e.x-s.batas.x,lokalY:e.y-s.batas.y});
  if(e.jenis==='lepas')this.idTangkapPointer=null;
  return s.id;
 }
 public async arahkanKeyboard(e:PeristiwaKeyboardDesktop):Promise<boolean>{
  const s=this.idFokus?this.permukaan.get(this.idFokus):undefined;
  if(!s||s.terlihat===false||!s.keyboard)return false;
  await s.keyboard(e);return true;
 }
 public async setFokus(id:string|null):Promise<boolean>{
  if(id===this.idFokus)return true;
  const next=id?this.permukaan.get(id):undefined;
  if(id&&(!next||next.terlihat===false))return false;
  const prev=this.idFokus?this.permukaan.get(this.idFokus):undefined;
  this.idFokus=id;if(prev)await prev.fokus?.(false);if(next){await next.fokus?.(true);this.naikkan(id!)}
  return true;
 }
 private urutkan():PermukaanDesktop[]{return this.urutan.map(id=>this.permukaan.get(id)).filter((s):s is PermukaanDesktop=>!!s)
  .sort((a,b)=>Number(a.selaluDiAtas??false)-Number(b.selaluDiAtas??false)||this.urutan.indexOf(a.id)-this.urutan.indexOf(b.id))}
 private tambahDamage(r:PersegiLayar):void{
  const clipped=this.irisan(r,this.batasLayar);if(!clipped)return;let merged=clipped;
  for(let i=this.damage.length-1;i>=0;i--)if(this.sentuh(this.damage[i],merged)){merged=this.gabung(this.damage[i],merged);this.damage.splice(i,1)}
  this.damage.push(merged);
 }
 private validRect(r:PersegiLayar):boolean{return [r.x,r.y,r.lebar,r.tinggi].every(Number.isFinite)&&r.lebar>0&&r.tinggi>0}
 private memuat(r:PersegiLayar,x:number,y:number):boolean{return x>=r.x&&y>=r.y&&x<r.x+r.lebar&&y<r.y+r.tinggi}
 private irisan(a:PersegiLayar,b:PersegiLayar):PersegiLayar|null{
  const x=Math.max(a.x,b.x),y=Math.max(a.y,b.y),right=Math.min(a.x+a.lebar,b.x+b.lebar),bottom=Math.min(a.y+a.tinggi,b.y+b.tinggi);
  return right<=x||bottom<=y?null:{x,y,lebar:right-x,tinggi:bottom-y};
 }
 private sentuh(a:PersegiLayar,b:PersegiLayar):boolean{return a.x<=b.x+b.lebar&&a.x+a.lebar>=b.x&&a.y<=b.y+b.tinggi&&a.y+a.tinggi>=b.y}
 private gabung(a:PersegiLayar,b:PersegiLayar):PersegiLayar{
  const x=Math.min(a.x,b.x),y=Math.min(a.y,b.y),right=Math.max(a.x+a.lebar,b.x+b.lebar),bottom=Math.max(a.y+a.tinggi,b.y+b.tinggi);
  return {x,y,lebar:right-x,tinggi:bottom-y};
 }
}