const HASIL=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const WILAYAH=new Set(['program','data','stack','heap','kernel']);
function wajib(obj,nama,metode){if(!obj||metode.some(m=>typeof obj[m]!=='function'))throw new TypeError(nama+' tidak lengkap: wajib menyediakan '+metode.join(', ')+'.');}
export function buatSistemMemoriTerpadu({pengelolaProses,isolasiMemori,vmm,pageFault,keamanan,heap,slab}={}){
 wajib(pengelolaProses,'Pengelola Proses Fase 12',['ambil','verifikasi','statistik']);
 wajib(isolasiMemori,'Isolasi Memori Fase 13',['ambil','verifikasi','statistik']);
 wajib(vmm,'Virtual Memory Manager Fase 14',['terjemahkan','verifikasi','statistik']);
 wajib(pageFault,'Page Fault Handler Fase 15',['daftarkanWilayah','akses','lepaskanWilayah','verifikasi','statistik']);
 wajib(keamanan,'Memory Guard Fase 17',['alokasikan','akses','lepaskan','verifikasi','statistik']);
 wajib(heap,'Kernel Heap Fase 18',['alokasikan','akses','lepaskan','verifikasi','statistik']);
 wajib(slab,'Slab Allocator Fase 19',['alokasikan','akses','lepaskan','verifikasi','statistik']);
 const alokasiAktif=new Map(),wilayahAktif=new Map(),audit=[];let nomor=1,ditolak=0;
 const catat=(kode,data={})=>{audit.push({urutan:audit.length+1,waktu:new Date().toISOString(),kode,...data});if(audit.length>2000)audit.shift();};
 function tolak(kode,pesan){ditolak++;catat(kode,{status:'DITOLAK',pesan});return HASIL([pesan],{kode});}
 function prosesAktif(pid){const p=pengelolaProses.ambil(pid);return p.valid&&p.proses.status==='aktif'?p.proses:null;}
 function hasilKomponen(r){return r?.valid===true;}
 function alokasikan({pemilik,ukuranByte,jenis='slab',kelas='kernel',izin=['baca','tulis'],tag='objek-memori-terpadu'}={}){
  if(!prosesAktif(pemilik))return tolak('PROSES_TIDAK_AKTIF','Pemilik harus PID proses yang masih aktif.');
  if(!Number.isSafeInteger(ukuranByte)||ukuranByte<1)return tolak('UKURAN_TIDAK_VALID','Ukuran alokasi harus bilangan byte positif.');
  if(!['slab','heap'].includes(jenis))return tolak('JENIS_ALOKASI_TIDAK_DIDUKUNG','Jenis alokasi hanya slab atau heap.');
  const r=jenis==='slab'?slab.alokasikan({pemilik,ukuranByte,kelas,izin,tag}):heap.alokasikan({pemilik,ukuranByte,kelas,izin,tag});
  if(!hasilKomponen(r)){ditolak++;catat('ALOKASI_GAGAL',{pemilik,jenis,errors:r.errors});return r;}
  const dasar=jenis==='slab'?r.objek:r.blok;
  const id='TERPADU-'+nomor++;
  const rekam={id,pemilik:String(pemilik),jenis,handle:{id:dasar.id,generasi:dasar.generasi,pemilik},ukuranByte,alamatFisik:dasar.alamatFisik,kelas,izin:[...izin],tag};
  alokasiAktif.set(id,rekam);catat('ALOKASI_TERPADU_BERHASIL',{id,pemilik,jenis,ukuranByte});
  return HASIL([],{alokasi:{...rekam,izin:[...rekam.izin]}});
 }
 function aksesAlokasi({id,offset=0,operasi='baca',mode}={}){
  const a=alokasiAktif.get(String(id??''));if(!a)return tolak('ALOKASI_TIDAK_DITEMUKAN','Handle alokasi terpadu tidak aktif.');
  const backend=a.jenis==='slab'?slab:heap;
  const r=backend.akses({...a.handle,offset,operasi,mode:mode??(a.kelas==='kernel'?'kernel':'pengguna')});
  if(!r.valid){ditolak++;catat('AKSES_ALOKASI_DITOLAK',{id:a.id,errors:r.errors});return r;}
  catat('AKSES_ALOKASI_DIIZINKAN',{id:a.id,operasi,offset});
  return HASIL([],{diizinkan:true,id:a.id,alamatFisik:r.alamatFisik});
 }
 function lepaskanAlokasi({id}={}){
  const a=alokasiAktif.get(String(id??''));if(!a)return tolak('ALOKASI_TIDAK_DITEMUKAN','Alokasi tidak ditemukan atau sudah dilepas.');
  const backend=a.jenis==='slab'?slab:heap;
  const r=backend.lepaskan(a.handle);
  if(!r.valid){ditolak++;catat('PELEPASAN_ALOKASI_GAGAL',{id:a.id,errors:r.errors});return r;}
  alokasiAktif.delete(a.id);catat('ALOKASI_TERPADU_DILEPAS',{id:a.id,jenis:a.jenis});
  return HASIL([],{id:a.id,dilepas:true,jenis:a.jenis,hasilBackend:r});
 }
 function daftarkanWilayah(pid,input={}){
  if(!prosesAktif(pid))return tolak('PROSES_TIDAK_AKTIF','Wilayah hanya dapat didaftarkan untuk proses aktif.');
  if(!WILAYAH.has(input.jenis??'data'))return tolak('JENIS_WILAYAH_TIDAK_VALID','Jenis wilayah memori tidak didukung.');
  const r=pageFault.daftarkanWilayah(pid,input);if(!r.valid){ditolak++;catat('PENDAFTARAN_WILAYAH_GAGAL',{pid,errors:r.errors});return r;}
  const id='WILAYAH-TERPADU-'+nomor++;wilayahAktif.set(id,{id,pid,wilayahId:r.wilayah.id,alamatVirtual:r.wilayah.alamatVirtual,jumlahHalaman:r.wilayah.jumlahHalaman,jenis:r.wilayah.jenis});
  catat('WILAYAH_TERPADU_DIDAFTARKAN',{id,pid,wilayahId:r.wilayah.id});
  return HASIL([],{wilayah:{...r.wilayah,id,wilayahId:r.wilayah.id}});
 }
 function aksesVirtual({pid,alamat,operasi='baca',mode='pengguna'}={}){
  const p=prosesAktif(pid);if(!p)return tolak('PROSES_TIDAK_AKTIF','Akses virtual memerlukan proses aktif.');
  const r=pageFault.akses({pid,alamat,operasi,mode});
  if(!r.valid){ditolak++;catat('AKSES_VIRTUAL_DITOLAK',{pid,alamat,errors:r.errors});return r;}
  catat('AKSES_VIRTUAL_DIIZINKAN',{pid,alamat,operasi,ditangani:r.ditangani});
  return HASIL([],{...r,pid,alamat});
 }
 function lepaskanWilayah({id}={}){
  const w=wilayahAktif.get(String(id??''));if(!w)return tolak('WILAYAH_TIDAK_DITEMUKAN','Wilayah terpadu tidak ditemukan.');
  const r=pageFault.lepaskanWilayah(w.pid,w.wilayahId);if(!r.valid)return r;
  wilayahAktif.delete(w.id);catat('WILAYAH_TERPADU_DILEPAS',{id:w.id,pid:w.pid,halamanDilepas:r.halamanDilepas});
  return HASIL([],{id:w.id,dilepas:true,halamanDilepas:r.halamanDilepas});
 }
 function verifikasi(){
  const komponen={proses:pengelolaProses.verifikasi(),isolasi:isolasiMemori.verifikasi(),vmm:vmm.verifikasi(),pageFault:pageFault.verifikasi(),keamanan:keamanan.verifikasi(),heap:heap.verifikasi(),slab:slab.verifikasi()};
  const errors=[];for(const [nama,r] of Object.entries(komponen))if(!r.valid)errors.push(...r.errors.map(e=>nama+': '+e));
  for(const a of alokasiAktif.values()){if(!prosesAktif(Number(a.pemilik)))errors.push('Alokasi '+a.id+' memiliki pemilik proses tidak aktif.');}
  for(const w of wilayahAktif.values()){if(!prosesAktif(w.pid))errors.push('Wilayah '+w.id+' memiliki proses tidak aktif.');}
  return HASIL(errors,{komponen,jumlahAlokasiTerpadu:alokasiAktif.size,jumlahWilayahTerpadu:wilayahAktif.size});
 }
 function statistik(){
  return {alokasiTerpaduAktif:alokasiAktif.size,wilayahTerpaduAktif:wilayahAktif.size,penolakanTerpadu:ditolak,proses:pengelolaProses.statistik(),isolasi:isolasiMemori.statistik(),vmm:vmm.statistik(),pageFault:pageFault.statistik(),keamanan:keamanan.statistik(),heap:heap.statistik(),slab:slab.statistik()};
 }
 return {
  alokasikan,aksesAlokasi,lepaskanAlokasi,daftarkanWilayah,aksesVirtual,lepaskanWilayah,
  inspeksiAlokasi(){return [...alokasiAktif.values()].map(x=>({...x,izin:[...x.izin]}));},
  inspeksiWilayah(){return [...wilayahAktif.values()].map(x=>({...x}));},
  verifikasi,statistik,
  ambilAudit({batas=100}={}){if(!Number.isSafeInteger(batas)||batas<1||batas>2000)return HASIL(['Batas audit harus 1–2000.']);return HASIL([],{audit:structuredClone(audit.slice(-batas))});},
  batasImplementasi(){return ['Phase 20 mengorkestrasi modul Fase 5 dan Fase 12–19 melalui kontrak API; allocator fisik proses, isolasi virtual, dan heap kernel masih memakai pool yang dikonfigurasi masing-masing.','Semua alamat, page table, slot, handle, canary, dan akses merupakan model metadata JavaScript; belum ada pointer native, byte RAM aktual, MMU/TLB CPU, atau exception page-fault hardware.','Belum ada penguncian SMP, per-CPU cache, DMA/IOMMU, swap, copy-on-write, atau pemulihan kegagalan perangkat keras.'];}
 };
}
