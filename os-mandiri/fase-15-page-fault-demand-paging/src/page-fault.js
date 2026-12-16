import {indeksHalaman} from '../../fase-14-virtual-memory-manager/src/vmm.js';
const HASIL=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const OPERASI=new Set(['baca','tulis','eksekusi']);
const JENIS=new Set(['program','data','stack','heap','kernel']);
const HALAMAN=4096;
const aman=x=>Number.isSafeInteger(x)&&x>=0;
export function buatPengelolaPageFault({pengelolaProses,isolasiMemori,vmm,pencatatLog=null}={}){
 if(!pengelolaProses||typeof pengelolaProses.ambil!=='function')throw new TypeError('Pengelola proses Fase 12 wajib tersedia.');
 if(!isolasiMemori||typeof isolasiMemori.ambil!=='function'||typeof isolasiMemori.buatRuang!=='function')throw new TypeError('Pengelola isolasi Fase 13 wajib tersedia.');
 if(!vmm||typeof vmm.terjemahkan!=='function'||typeof vmm.petakan!=='function'||typeof vmm.hapus!=='function')throw new TypeError('Virtual Memory Manager Fase 14 wajib tersedia.');
 const wilayah=new Map(),pemetaan=new Map();let nomorWilayah=1,fault=0,tertangani=0,ditolak=0,halamanDimuat=0,cacheHit=0;
 const log=(kodeEvent,pesan,pid,tingkat='INFO')=>{if(pencatatLog)pencatatLog.catat({tingkat,komponen:'kernel',kodeEvent,pesan,prosesId:pid,konteks:{fase:15}});};
 const daftar=pid=>wilayah.get(pid)??[];
 const halaman=alamat=>Math.floor(alamat/HALAMAN)*HALAMAN;
 const prosesAktif=pid=>{const p=pengelolaProses.ambil(pid);return p.valid&&p.proses.status==='aktif'?p.proses:null;};
 function wilayahUntuk(pid,alamat){return daftar(pid).find(w=>alamat>=w.alamatVirtual&&alamat<w.alamatVirtual+w.ukuran)??null;}
 function halamanTerpetakan(pid,alamat){const r=isolasiMemori.ambil(pid);if(!r.valid)return null;return r.ruang.pemetaan.find(m=>alamat>=m.alamatVirtual&&alamat<m.alamatVirtual+m.ukuran)??null;}
 function daftarkanWilayah(pid,input={}){
  const p=prosesAktif(pid);if(!p)return HASIL(['Proses tidak ditemukan atau tidak aktif.']);
  const alamatVirtual=input.alamatVirtual,jumlahHalaman=input.jumlahHalaman,izin=input.izin??['baca','tulis'],jenis=input.jenis??'data',ruang=input.ruang??'pengguna';
  const e=[];
  if(!aman(alamatVirtual)||alamatVirtual%HALAMAN)e.push('Alamat awal wilayah harus aman dan selaras 4 KiB.');
  if(!Number.isSafeInteger(jumlahHalaman)||jumlahHalaman<1||jumlahHalaman>65536)e.push('Jumlah halaman wilayah harus 1–65536.');
  if(!Array.isArray(izin)||izin.length===0||izin.some(x=>!OPERASI.has(x))||new Set(izin).size!==izin.length)e.push('Daftar izin wilayah tidak valid.');
  if(izin.includes('tulis')&&izin.includes('eksekusi'))e.push('Wilayah W+X dilarang.');
  if(!JENIS.has(jenis))e.push('Jenis wilayah demand paging tidak didukung.');
  if(!['pengguna','kernel'].includes(ruang)||ruang==='kernel'&&jenis!=='kernel')e.push('Ruang wilayah tidak valid.');
  const ukuran=jumlahHalaman*HALAMAN,akhir=alamatVirtual+ukuran;
  if(Number.isSafeInteger(akhir)===false)e.push('Rentang wilayah melampaui bilangan aman.');
  if(e.length)return HASIL(e);
  if(daftar(pid).some(w=>alamatVirtual<w.alamatVirtual+w.ukuran&&w.alamatVirtual<akhir))return HASIL(['Wilayah demand paging bertumpang tindih.']);
  const ruangAda=isolasiMemori.buatRuang(pid);if(!ruangAda.valid)return HASIL(ruangAda.errors);
  const r={id:nomorWilayah++,pid,arsitektur:p.arsitektur,alamatVirtual,ukuran,jumlahHalaman,izin:[...izin],jenis,ruang,status:'terdaftar',halamanDimuat:0,waktuDaftar:Date.now()};
  wilayah.set(pid,[...daftar(pid),r]);pemetaan.set(r.id,new Map());log('WILAYAH_LAZY_DIDAFTARKAN','Wilayah demand paging didaftarkan tanpa alokasi halaman fisik.',pid);
  return HASIL([],{wilayah:{...r,izin:[...r.izin]}});
 }
 function tanganiFault({pid,alamat,operasi='baca',mode='pengguna'}={}){
  fault++;
  if(!Number.isSafeInteger(pid)||pid<1||!aman(alamat)||!OPERASI.has(operasi)||!['pengguna','kernel'].includes(mode)){ditolak++;return HASIL(['Parameter page fault tidak valid.'],{jenisFault:'PARAMETER_TIDAK_VALID',ditangani:false});}
  const p=prosesAktif(pid);if(!p){ditolak++;log('PAGE_FAULT_PROSES_TIDAK_AKTIF','Page fault ditolak untuk proses nonaktif.',pid,'WARN');return HASIL(['Proses tidak aktif atau tidak ditemukan.'],{jenisFault:'PROSES_TIDAK_AKTIF',ditangani:false});}
  const ix=indeksHalaman(alamat);if(!ix.valid){ditolak++;return HASIL(ix.errors,{jenisFault:'ALAMAT_TIDAK_KANONIS',ditangani:false});}
  const va=halaman(alamat),ada=halamanTerpetakan(pid,alamat);
  if(ada){
   const cek=vmm.terjemahkan(pid,alamat,{operasi,mode});
   if(cek.valid){cacheHit++;return HASIL([],{jenisFault:'FAULT_SPURIOUS',ditangani:false,akses:cek});}
   ditolak++;log('PAGE_FAULT_PELANGGARAN_IZIN','Akses halaman yang telah dipetakan ditolak.',pid,'WARN');
   return HASIL(cek.errors,{jenisFault:ada.ruang==='kernel'&&mode!=='kernel'?'PROTEKSI_KERNEL':'PELANGGARAN_IZIN',ditangani:false,pemetaanId:ada.id});
  }
  const w=wilayahUntuk(pid,alamat);
  if(!w){ditolak++;log('PAGE_FAULT_ALAMAT_INVALID','Alamat fault tidak berada di wilayah virtual yang terdaftar.',pid,'WARN');return HASIL(['Alamat berada di luar seluruh wilayah virtual yang terdaftar.'],{jenisFault:'ALAMAT_TIDAK_VALID',ditangani:false});}
  if(!w.izin.includes(operasi)||w.ruang==='kernel'&&mode!=='kernel'){ditolak++;log('PAGE_FAULT_PROTEKSI','Izin wilayah tidak mengizinkan operasi yang diminta.',pid,'WARN');return HASIL(['Akses ditolak oleh izin wilayah demand paging.'],{jenisFault:w.ruang==='kernel'&&mode!=='kernel'?'PROTEKSI_KERNEL':'PELANGGARAN_IZIN',ditangani:false,wilayahId:w.id});}
  const hasilPeta=vmm.petakan(pid,{alamatVirtual:va,jumlahHalaman:1,izin:w.izin,jenis:w.jenis,ruang:w.ruang});
  if(!hasilPeta.valid){ditolak++;log('PAGE_FAULT_ALOKASI_GAGAL','Pemuatan halaman tertunda gagal.',pid,'WARN');return HASIL(hasilPeta.errors,{jenisFault:'KEKURANGAN_MEMORI_ATAU_PEMETAAN',ditangani:false,wilayahId:w.id});}
  const peta=hasilPeta.pemetaan;
  pemetaan.get(w.id).set(va,peta.id);w.halamanDimuat++;halamanDimuat++;tertangani++;
  const akses=vmm.terjemahkan(pid,alamat,{operasi,mode});
  if(!akses.valid){vmm.hapus(pid,peta.id);pemetaan.get(w.id).delete(va);w.halamanDimuat--;halamanDimuat--;ditolak++;return HASIL(akses.errors,{jenisFault:'KEGAGALAN_VERIFIKASI_SETELAH_PETA',ditangani:false});}
  log('PAGE_FAULT_DITANGANI','Halaman virtual dimuat secara tertunda dan dipetakan.',pid);
  return HASIL([],{jenisFault:'PAGE_NOT_PRESENT',ditangani:true,pid,wilayahId:w.id,alamatVirtual:va,alamatFisik:peta.alamatFisik,pemetaanId:peta.id,operasi,akses});
 }
 function akses({pid,alamat,operasi='baca',mode='pengguna'}={}){
  const r=vmm.terjemahkan(pid,alamat,{operasi,mode});
  if(r.valid)return HASIL([],{ditangani:false,akses:r});
  const f=tanganiFault({pid,alamat,operasi,mode});
  return f.valid?HASIL([],{ditangani:f.ditangani,fault:f,akses:f.akses}):f;
 }
 function lepaskanWilayah(pid,id){
  const daftarWilayah=daftar(pid),i=daftarWilayah.findIndex(w=>w.id===id);if(i<0)return HASIL(['Wilayah tidak ditemukan.']);
  const w=daftarWilayah[i],maps=pemetaan.get(id)??new Map();
  for(const mapId of maps.values()){const r=vmm.hapus(pid,mapId);if(!r.valid)return HASIL(r.errors,{wilayahId:id});}
  wilayah.set(pid,daftarWilayah.filter(x=>x.id!==id));pemetaan.delete(id);halamanDimuat-=maps.size;w.status='dilepas';log('WILAYAH_LAZY_DILEPAS','Wilayah dan seluruh halaman demand paging dilepas.',pid);
  return HASIL([],{pid,wilayahId:id,halamanDilepas:maps.size});
 }
 function verifikasi(){
  const e=[];let total=0;
  for(const [pid,daftarWilayah] of wilayah)for(const w of daftarWilayah){
   const maps=pemetaan.get(w.id)??new Map();
   if(maps.size!==w.halamanDimuat)e.push('Jumlah halaman wilayah '+w.id+' tidak konsisten.');
   for(const [va,id] of maps){const m=halamanTerpetakan(pid,va);if(!m||m.id!==id)e.push('Pemetaan demand page '+id+' tidak ditemukan pada isolasi memori.');}
   if(maps.size>w.jumlahHalaman)e.push('Jumlah halaman termuat melebihi reservasi wilayah.');
   total+=maps.size;
  }
  const v=vmm.verifikasi();if(!v.valid)e.push(...v.errors);
  return HASIL(e,{jumlahWilayah:[...wilayah.values()].reduce((n,x)=>n+x.length,0),halamanDemandDimuat:total});
 }
 return {
  daftarkanWilayah,
  tanganiFault,
  akses,
  lepaskanWilayah,
  daftar(pid){return daftar(pid).map(w=>({...w,izin:[...w.izin]}));},
  verifikasi,
  statistik(){return {jumlahWilayah:[...wilayah.values()].reduce((n,x)=>n+x.length,0),pageFault:fault,ditangani:tertangani,ditolak,halamanDemandDimuat:halamanDimuat,aksesTanpaFault:cacheHit};},
  batasImplementasi(){return ['Page fault dan demand paging merupakan model perangkat lunak; belum terhubung ke exception vector CPU atau ISR hardware.','Halaman yang dimuat dibuat melalui allocator dan pemetaan Fase 13/14; isi halaman tidak benar-benar di-zero-fill atau dibaca dari disk.','Belum ada swap, backing store, file mapping, copy-on-write, page replacement, atau page-fault recovery assembly.','Belum ada aktivasi MMU, CR2/CR3, TTBR, TLB hardware, atau proteksi memori CPU aktif.'];}
 };
}
