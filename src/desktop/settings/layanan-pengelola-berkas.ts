/** Fase 512 — akses direktori aktual dan aksi Buka dengan dari host native. */
export interface BerkasNative {nama:string;jalur:string;jenis:'berkas'|'direktori';ukuran?:number}
const JALUR=/^\/(?:[^\0\\]|\\[^\0]){1,1023}$/;
export function normalisasiDaftarBerkas(raw:unknown):BerkasNative[]|null {
 if(!Array.isArray(raw)||raw.length>5000)return null;
 const hasil:BerkasNative[]=[];const jalur=new Set<string>();
 for(const item of raw){
  if(!item||typeof item!=='object'||Array.isArray(item))return null;
  const x=item as Record<string,unknown>;
  if(typeof x.nama!=='string'||!x.nama.trim()||x.nama.length>255||
   typeof x.jalur!=='string'||!JALUR.test(x.jalur)||x.jalur.split('/').includes('..')||
   (x.jenis!=='berkas'&&x.jenis!=='direktori')||
   (x.ukuran!==undefined&&(!Number.isSafeInteger(x.ukuran)||Number(x.ukuran)<0)))return null;
  if(jalur.has(x.jalur))return null;jalur.add(x.jalur);
  hasil.push({nama:x.nama,jalur:x.jalur,jenis:x.jenis, ...(x.ukuran===undefined?{}:{ukuran:Number(x.ukuran)})});
 }
 return hasil;
}
function host(){if(typeof window==='undefined')return undefined;const h=window.nusantaraNative?.pengelolaBerkas;
 return window.nusantaraNative?.versiApi===1&&h&&typeof h.bacaDirektori==='function'&&typeof h.bukaDengan==='function'?h:undefined;}
export async function bacaDiretorioBerkas(jalur:string):Promise<{tersedia:boolean;berkas:BerkasNative[];pesan:string}>{
 const h=host();if(!h)return{tersedia:false,berkas:[],pesan:'Host native Pengelola Berkas belum tersedia.'};
 if(typeof jalur!=='string'||!JALUR.test(jalur)||jalur.split('/').includes('..'))return{tersedia:false,berkas:[],pesan:'Jalur direktori tidak valid.'};
 try{const daftar=normalisasiDaftarBerkas(await h.bacaDirektori(jalur));
 return daftar===null?{tersedia:false,berkas:[],pesan:'Host mengirim daftar berkas yang tidak valid.'}:{tersedia:true,berkas:daftar,pesan:'Daftar dibaca dari penyimpanan native.'};}
 catch{return{tersedia:false,berkas:[],pesan:'Tidak dapat membaca direktori dari host native.'};}
}
export async function bukaBerkasDenganNative(jalur:string):Promise<{berhasil:boolean;pesan:string}>{
 const h=host();if(!h)return{berhasil:false,pesan:'Fitur Buka dengan membutuhkan host native.'};
 if(typeof jalur!=='string'||!JALUR.test(jalur)||jalur.split('/').includes('..'))return{berhasil:false,pesan:'Jalur berkas tidak valid.'};
 try{const r=await h.bukaDengan(jalur);
 if(!r||typeof r!=='object'||Array.isArray(r)||(r as Record<string,unknown>).berhasil!==true)
 return{berhasil:false,pesan:r&&typeof r==='object'&&typeof (r as Record<string,unknown>).pesan==='string'?String((r as Record<string,unknown>).pesan).slice(0,200):'Host tidak mengonfirmasi pembukaan berkas.'};
 return{berhasil:true,pesan:typeof (r as Record<string,unknown>).pesan==='string'?String((r as Record<string,unknown>).pesan).slice(0,200):'Permintaan diterima oleh host native.'};
 }catch{return{berhasil:false,pesan:'Host gagal membuka berkas.'};}
}
