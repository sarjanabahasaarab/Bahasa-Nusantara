export interface KomponenPerangkatLunak {id:string;nama:string;kategori:string;versi?:string;sumber?:string;status?:string;}
export interface LayananSistem {id:string;nama:string;status:string;mulaiOtomatis?:boolean;deskripsi?:string;}
const teks=(v:unknown,max=180):string|undefined=>typeof v==='string'&&v.trim().length>0&&v.length<=max?v.trim():undefined;
function daftar<T>(data:unknown,kunci:string,bentuk:(item:Record<string,unknown>)=>T|undefined):T[]|undefined{
 if(!data||typeof data!=='object'||Array.isArray(data))return undefined;
 const nilai=(data as Record<string,unknown>)[kunci];if(!Array.isArray(nilai)||nilai.length>500)return undefined;
 const hasil:T[]=[];for(const item of nilai){if(!item||typeof item!=='object'||Array.isArray(item))continue;const valid=bentuk(item as Record<string,unknown>);if(valid)hasil.push(valid);}return hasil;
}
export function normalisasiKomponenPerangkatLunak(data:unknown):KomponenPerangkatLunak[]|undefined{
 return daftar(data,'komponen',d=>{const id=teks(d.id,128),nama=teks(d.nama),kategori=teks(d.kategori,80);if(!id||!nama||!kategori)return undefined;return{id,nama,kategori,versi:teks(d.versi,80),sumber:teks(d.sumber),status:teks(d.status,80)};});
}
export function normalisasiLayananSistem(data:unknown):LayananSistem[]|undefined{
 return daftar(data,'layanan',d=>{const id=teks(d.id,128),nama=teks(d.nama),status=teks(d.status,80);if(!id||!nama||!status)return undefined;return{id,nama,status,mulaiOtomatis:typeof d.mulaiOtomatis==='boolean'?d.mulaiOtomatis:undefined,deskripsi:teks(d.deskripsi)};});
}
