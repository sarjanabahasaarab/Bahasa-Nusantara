/** Fase 511 — asosiasi jenis berkas dan protokol dengan aplikasi bawaan. */
export const JENIS_ASOSIASI_BAWAAN = [
 {jenis:'web',label:'Tautan web',ekstensi:'HTTP dan HTTPS'},
 {jenis:'teks',label:'Dokumen teks',ekstensi:'.txt, .md'},
 {jenis:'dokumen',label:'Dokumen',ekstensi:'.pdf, .docx, .odt'},
 {jenis:'gambar',label:'Gambar',ekstensi:'.png, .jpg, .jpeg, .gif, .webp'},
 {jenis:'audio',label:'Audio',ekstensi:'.mp3, .wav, .ogg, .flac'},
 {jenis:'video',label:'Video',ekstensi:'.mp4, .webm, .mkv'},
 {jenis:'web-lokal',label:'Halaman web lokal',ekstensi:'.html, .htm'},
 {jenis:'nusantara',label:'Berkas NUSANTARA',ekstensi:'.nusantara'},
 {jenis:'nas',label:'Paket aplikasi NUSANTARA',ekstensi:'.nas'},
] as const;
export type JenisAsosiasiBawaan = typeof JENIS_ASOSIASI_BAWAAN[number]['jenis'];
export interface EntriAsosiasiBawaan {
 jenis: JenisAsosiasiBawaan;
 idAplikasi: string;
 namaAplikasi: string;
 tersedia: boolean;
}
const ID=/^[a-z0-9][a-z0-9._-]{0,119}$/i;
function hostBawaan() {
 if(typeof window==='undefined') return undefined;
 const host=window.nusantaraNative;
 if(host?.versiApi!==1 || !host.aplikasiBawaan ||
  typeof host.aplikasiBawaan.bacaAsosiasi!=='function' ||
  typeof host.aplikasiBawaan.aturAsosiasi!=='function') return undefined;
 return host.aplikasiBawaan;
}
export function normalisasiAsosiasiBawaan(raw:unknown):EntriAsosiasiBawaan[]|null {
 if(!Array.isArray(raw)||raw.length>1000) return null;
 const jenisValid=JENIS_ASOSIASI_BAWAAN.map(x=>x.jenis) as readonly string[];
 const hasil:EntriAsosiasiBawaan[]=[]; const unik=new Set<string>();
 for(const item of raw) {
  if(!item||typeof item!=='object'||Array.isArray(item)) return null;
  const x=item as Record<string,unknown>;
  if(typeof x.jenis!=='string'||!jenisValid.includes(x.jenis)||
   typeof x.idAplikasi!=='string'||!ID.test(x.idAplikasi)||
   typeof x.namaAplikasi!=='string'||!x.namaAplikasi.trim()||x.namaAplikasi.length>120||
   typeof x.tersedia!=='boolean') return null;
  if(unik.has(x.jenis)) return null;
  unik.add(x.jenis);
  hasil.push({jenis:x.jenis as JenisAsosiasiBawaan,idAplikasi:x.idAplikasi,namaAplikasi:x.namaAplikasi,tersedia:x.tersedia});
 }
 return hasil;
}
export async function bacaAsosiasiAplikasiBawaan():Promise<{tersedia:boolean;entri:EntriAsosiasiBawaan[];pesan:string}> {
 const host=hostBawaan();
 if(!host) return {tersedia:false,entri:[],pesan:'Host native belum menyediakan layanan aplikasi bawaan. Asosiasi sistem tidak diubah.'};
 try {
  const entri=normalisasiAsosiasiBawaan(await host.bacaAsosiasi());
  return entri===null?{tersedia:false,entri:[],pesan:'Data asosiasi dari host tidak valid.'}:
   {tersedia:true,entri,pesan:'Asosiasi dibaca dari host native.'};
 } catch { return {tersedia:false,entri:[],pesan:'Gagal membaca asosiasi aplikasi bawaan.'}; }
}
export async function aturAsosiasiAplikasiBawaan(jenis:string,idAplikasi:string):Promise<{berhasil:boolean;pesan:string}> {
 const host=hostBawaan();
 if(!host) return {berhasil:false,pesan:'Layanan aplikasi bawaan native belum tersedia.'};
 if(!(JENIS_ASOSIASI_BAWAAN as readonly {jenis:string}[]).some(x=>x.jenis===jenis)||!ID.test(idAplikasi))
  return {berhasil:false,pesan:'Jenis berkas atau ID aplikasi tidak valid.'};
 try {
  const raw=await host.aturAsosiasi({jenis,idAplikasi});
  if(!raw||typeof raw!=='object'||Array.isArray(raw)||(raw as Record<string,unknown>).berhasil!==true)
   return {berhasil:false,pesan:raw&&typeof raw==='object'&&typeof (raw as Record<string,unknown>).pesan==='string'?String((raw as Record<string,unknown>).pesan).slice(0,240):'Host tidak mengonfirmasi perubahan asosiasi.'};
  return {berhasil:true,pesan:typeof (raw as Record<string,unknown>).pesan==='string'?String((raw as Record<string,unknown>).pesan).slice(0,240):'Asosiasi diperbarui oleh host.'};
 } catch { return {berhasil:false,pesan:'Perubahan asosiasi gagal. Muat ulang status dari host.'}; }
}
