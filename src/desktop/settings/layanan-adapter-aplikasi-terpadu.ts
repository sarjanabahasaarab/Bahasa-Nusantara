import type { KontrakHostNativeV1 } from './kontrak-host-native';
export type PlatformAdapter = 'linux'|'windows'|'macos'|'android'|'nusantara';
export type FormatAdapter = 'deb'|'rpm'|'flatpak'|'snap'|'appimage'|'exe'|'msi'|'dmg'|'pkg'|'apk'|'aab'|'nas';
export type OperasiAdapter = 'inventaris'|'pasang'|'hapus'|'perbarui'|'pulihkan';
export interface AdapterAplikasiTerpadu { id:string; platform:PlatformAdapter; format:FormatAdapter; tersedia:boolean; operasi:OperasiAdapter[]; keterangan:string; }
const PLATFORM:PlatformAdapter[]=['linux','windows','macos','android','nusantara'];
const FORMAT:FormatAdapter[]=['deb','rpm','flatpak','snap','appimage','exe','msi','dmg','pkg','apk','aab','nas'];
const OPERASI:OperasiAdapter[]=['inventaris','pasang','hapus','perbarui','pulihkan'];
const FORMAT_PLATFORM:Record<FormatAdapter,PlatformAdapter>={deb:'linux',rpm:'linux',flatpak:'linux',snap:'linux',appimage:'linux',exe:'windows',msi:'windows',dmg:'macos',pkg:'macos',apk:'android',aab:'android',nas:'nusantara'};
const ID=/^[a-z0-9][a-z0-9._-]{0,79}$/i;
export function normalisasiAdapterAplikasi(raw:unknown):AdapterAplikasiTerpadu[]|null {
 if(!Array.isArray(raw)||raw.length>100)return null;
 const hasil:AdapterAplikasiTerpadu[]=[];const unik=new Set<string>();
 for(const item of raw){
  if(!item||typeof item!=='object'||Array.isArray(item))return null;
  const x=item as Record<string,unknown>;
  if(typeof x.id!=='string'||!ID.test(x.id)||unik.has(x.id)||
   typeof x.platform!=='string'||!PLATFORM.includes(x.platform as PlatformAdapter)||
   typeof x.format!=='string'||!FORMAT.includes(x.format as FormatAdapter)||
   (typeof x.platform==='string'&&typeof x.format==='string'&&FORMAT_PLATFORM[x.format as FormatAdapter]!==x.platform)||
   typeof x.tersedia!=='boolean'||!Array.isArray(x.operasi)||x.operasi.length>OPERASI.length||
   !x.operasi.every(op=>typeof op==='string'&&OPERASI.includes(op as OperasiAdapter))||
   new Set(x.operasi).size!==x.operasi.length||
   typeof x.keterangan!=='string'||x.keterangan.length>240)return null;
  if(!x.tersedia&&x.operasi.length>0)return null;
  unik.add(x.id);hasil.push({id:x.id,platform:x.platform as PlatformAdapter,format:x.format as FormatAdapter,tersedia:x.tersedia,operasi:[...x.operasi] as OperasiAdapter[],keterangan:x.keterangan});
 }
 return hasil.sort((a,b)=>a.platform.localeCompare(b.platform,'id')||a.format.localeCompare(b.format,'id'));
}
export async function bacaAdapterAplikasiTerpadu():Promise<{tersedia:boolean;adapter:AdapterAplikasiTerpadu[];pesan:string}>{
 if(typeof window==='undefined')return{tersedia:false,adapter:[],pesan:'Katalog adapter hanya tersedia melalui host native.'};
 const host=window.nusantaraNative as KontrakHostNativeV1|undefined;
 const baca=host?.pengelolaAplikasi?.bacaAdapterTersedia;
 if(host?.versiApi!==1||typeof baca!=='function')return{tersedia:false,adapter:[],pesan:'Host belum menyediakan inventaris adapter aplikasi terpadu.'};
 try{
  const raw=await baca();
  if(!raw||typeof raw!=='object'||Array.isArray(raw))return{tersedia:false,adapter:[],pesan:'Respons adapter host tidak valid.'};
  const data=raw as Record<string,unknown>;
  if(data.berhasil!==true)return{tersedia:false,adapter:[],pesan:typeof data.pesan==='string'?data.pesan.slice(0,240):'Host gagal membaca adapter.'};
  const adapter=normalisasiAdapterAplikasi(data.adapter);
  return adapter===null?{tersedia:false,adapter:[],pesan:'Katalog adapter ditolak karena metadata tidak valid.'}:{tersedia:true,adapter,pesan:'Kemampuan adapter dibaca dari host native.'};
 }catch{return{tersedia:false,adapter:[],pesan:'Gagal membaca kemampuan adapter dari host native.'};}
}
