/** Fase 511/513 — asosiasi dan katalog aplikasi bawaan yang disediakan host native. */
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
export interface EntriAsosiasiBawaan { jenis: JenisAsosiasiBawaan; idAplikasi: string; namaAplikasi: string; tersedia: boolean; }
export interface AplikasiTersediaBawaan { id: string; nama: string; jenisDidukung: JenisAsosiasiBawaan[]; versi?: string; }
const ID=/^[a-z0-9][a-z0-9._-]{0,119}$/i;
const JENIS_VALID=JENIS_ASOSIASI_BAWAAN.map(x=>x.jenis) as readonly string[];
export const BATAS_WAKTU_KATALOG_APLIKASI_BAWAAN_MS=15_000;
async function denganBatasWaktu<T>(operasi:()=>Promise<T>,batasWaktuMs:number):Promise<T> {
 let pengaturWaktu:ReturnType<typeof setTimeout>|undefined;
 try {
  return await Promise.race([
   Promise.resolve().then(operasi),
   new Promise<never>((_,reject)=>{pengaturWaktu=setTimeout(()=>reject(new Error('batas-waktu')),batasWaktuMs);})
  ]);
 } finally {if(pengaturWaktu!==undefined)clearTimeout(pengaturWaktu);}
}
function batasWaktuValid(nilai:number):boolean{return Number.isFinite(nilai)&&nilai>=1&&nilai<=60_000;}
function hostBawaan() {
 if(typeof window==='undefined') return undefined;
 const host=window.nusantaraNative, api=host?.aplikasiBawaan;
 if(host?.versiApi!==1 || !api || typeof api.bacaAsosiasi!=='function' || typeof api.aturAsosiasi!=='function') return undefined;
 return api;
}
export function normalisasiAsosiasiBawaan(raw:unknown):EntriAsosiasiBawaan[]|null {
 if(!Array.isArray(raw)||raw.length>1000) return null;
 const hasil:EntriAsosiasiBawaan[]=[]; const unik=new Set<string>();
 for(const item of raw) {
  if(!item||typeof item!=='object'||Array.isArray(item)) return null;
  const x=item as Record<string,unknown>;
  if(typeof x.jenis!=='string'||!JENIS_VALID.includes(x.jenis)||typeof x.idAplikasi!=='string'||!ID.test(x.idAplikasi)||
   typeof x.namaAplikasi!=='string'||!x.namaAplikasi.trim()||x.namaAplikasi.length>120||typeof x.tersedia!=='boolean') return null;
  if(unik.has(x.jenis)) return null; unik.add(x.jenis);
  hasil.push({jenis:x.jenis as JenisAsosiasiBawaan,idAplikasi:x.idAplikasi,namaAplikasi:x.namaAplikasi,tersedia:x.tersedia});
 }
 return hasil;
}
export function normalisasiDaftarAplikasiBawaan(raw:unknown,jenis:string):AplikasiTersediaBawaan[]|null {
 if(!JENIS_VALID.includes(jenis)||!Array.isArray(raw)||raw.length>5000) return null;
 const hasil:AplikasiTersediaBawaan[]=[]; const unik=new Set<string>();
 for(const item of raw) {
  if(!item||typeof item!=='object'||Array.isArray(item)) return null;
  const x=item as Record<string,unknown>;
  if(typeof x.id!=='string'||!ID.test(x.id)||typeof x.nama!=='string'||!x.nama.trim()||x.nama.length>120||
   !Array.isArray(x.jenisDidukung)||x.jenisDidukung.length===0||x.jenisDidukung.length>JENIS_VALID.length||
   !x.jenisDidukung.every(k=>typeof k==='string'&&JENIS_VALID.includes(k))||
   new Set(x.jenisDidukung).size!==x.jenisDidukung.length||
   (x.versi!==undefined&&(typeof x.versi!=='string'||!x.versi.trim()||x.versi.length>40))) return null;
  if(unik.has(x.id)||!x.jenisDidukung.includes(jenis)) return null;
  unik.add(x.id);
  hasil.push({id:x.id,nama:x.nama.trim(),jenisDidukung:x.jenisDidukung as JenisAsosiasiBawaan[],...(x.versi?{versi:(x.versi as string).trim()}:{})});
 }
 return hasil.sort((a,b)=>a.nama.localeCompare(b.nama,'id'));
}
export async function daftarAplikasiBawaan(jenis:string,batasWaktuMs=BATAS_WAKTU_KATALOG_APLIKASI_BAWAAN_MS):Promise<{tersedia:boolean;aplikasi:AplikasiTersediaBawaan[];pesan:string}> {
 const host=hostBawaan();
 if(!batasWaktuValid(batasWaktuMs))return{tersedia:false,aplikasi:[],pesan:'Batas waktu katalog aplikasi tidak valid.'};
 if(!host||typeof host.daftarAplikasiTersedia!=='function')return{tersedia:false,aplikasi:[],pesan:'Host native belum menyediakan katalog aplikasi terpasang.'};
 if(!JENIS_VALID.includes(jenis))return{tersedia:false,aplikasi:[],pesan:'Jenis berkas tidak dikenal.'};
 try {
  const respons=await denganBatasWaktu(()=>host.daftarAplikasiTersedia(jenis),batasWaktuMs);
  const aplikasi=normalisasiDaftarAplikasiBawaan(respons,jenis);
  return aplikasi===null?{tersedia:false,aplikasi:[],pesan:'Katalog aplikasi dari host tidak valid.'}:
   {tersedia:true,aplikasi,pesan:aplikasi.length?'Daftar aplikasi kompatibel dimuat dari host native.':'Tidak ada aplikasi terpasang yang dinyatakan kompatibel.'};
 } catch(error){return{tersedia:false,aplikasi:[],pesan:error instanceof Error&&error.message==='batas-waktu'?'Host terlalu lama merespons katalog aplikasi. Coba muat ulang.':'Gagal membaca katalog aplikasi terpasang.'};}
}
export async function bacaAsosiasiAplikasiBawaan(batasWaktuMs=BATAS_WAKTU_KATALOG_APLIKASI_BAWAAN_MS):Promise<{tersedia:boolean;entri:EntriAsosiasiBawaan[];pesan:string}> {
 if(!batasWaktuValid(batasWaktuMs))return{tersedia:false,entri:[],pesan:'Batas waktu layanan aplikasi tidak valid.'};
 const host=hostBawaan();if(!host)return{tersedia:false,entri:[],pesan:'Host native belum menyediakan layanan aplikasi bawaan. Asosiasi sistem tidak diubah.'};
 try {const entri=normalisasiAsosiasiBawaan(await denganBatasWaktu(()=>host.bacaAsosiasi(),batasWaktuMs));
  return entri===null?{tersedia:false,entri:[],pesan:'Data asosiasi dari host tidak valid.'}:{tersedia:true,entri,pesan:'Asosiasi dibaca dari host native.'};
 }catch(error){return{tersedia:false,entri:[],pesan:error instanceof Error&&error.message==='batas-waktu'?'Host terlalu lama membaca asosiasi aplikasi. Coba muat ulang.':'Gagal membaca asosiasi aplikasi bawaan.'};}
}
export async function aturAsosiasiAplikasiBawaan(jenis:string,idAplikasi:string,batasWaktuMs=BATAS_WAKTU_KATALOG_APLIKASI_BAWAAN_MS):Promise<{berhasil:boolean;pesan:string}> {
 if(!batasWaktuValid(batasWaktuMs))return{berhasil:false,pesan:'Batas waktu layanan aplikasi tidak valid.'};
 const host=hostBawaan();if(!host)return{berhasil:false,pesan:'Layanan aplikasi bawaan native belum tersedia.'};
 if(!JENIS_VALID.includes(jenis)||!ID.test(idAplikasi))return{berhasil:false,pesan:'Jenis berkas atau ID aplikasi tidak valid.'};
 if(typeof host.daftarAplikasiTersedia!=='function')return{berhasil:false,pesan:'Host belum menyediakan katalog aplikasi; perubahan ditolak.'};
 try {
  const daftar=normalisasiDaftarAplikasiBawaan(await denganBatasWaktu(()=>host.daftarAplikasiTersedia(jenis),batasWaktuMs),jenis);
  if(!daftar)return{berhasil:false,pesan:'Katalog aplikasi tidak valid; asosiasi dibatalkan.'};
  if(!daftar.some(x=>x.id===idAplikasi))return{berhasil:false,pesan:'Aplikasi tidak tercatat terpasang atau tidak kompatibel; asosiasi dibatalkan.'};
  const raw=await denganBatasWaktu(()=>host.aturAsosiasi({jenis,idAplikasi}),batasWaktuMs);
  if(!raw||typeof raw!=='object'||Array.isArray(raw)||(raw as Record<string,unknown>).berhasil!==true)
   return{berhasil:false,pesan:raw&&typeof raw==='object'&&typeof (raw as Record<string,unknown>).pesan==='string'?String((raw as Record<string,unknown>).pesan).slice(0,240):'Host tidak mengonfirmasi perubahan asosiasi.'};
  return{berhasil:true,pesan:typeof (raw as Record<string,unknown>).pesan==='string'?String((raw as Record<string,unknown>).pesan).slice(0,240):'Asosiasi diperbarui oleh host.'};
 }catch(error){return{berhasil:false,pesan:error instanceof Error&&error.message==='batas-waktu'?'Host terlalu lama menyelesaikan operasi asosiasi. Periksa ulang status sebelum mencoba lagi.':'Perubahan asosiasi gagal. Muat ulang status dari host.'};}
}
