const UKURAN_CACHE=[16,32,64,128,256,512,1024,2048];
const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const ownerKey=x=>String(x);
export function buatPengelolaSlab({heap,ukuranSlab=4096,ukuranCache=UKURAN_CACHE,slotCadangan=0,batasSlabPerCache=256}={}){
 if(!heap||typeof heap.alokasikan!=='function'||typeof heap.lepaskan!=='function'||typeof heap.akses!=='function')throw new TypeError('Kernel Heap Manager Fase 18 wajib tersedia.');
 if(!Number.isSafeInteger(ukuranSlab)||ukuranSlab<256)throw new RangeError('Ukuran slab minimal 256 byte.');
 if(!Number.isSafeInteger(batasSlabPerCache)||batasSlabPerCache<1)throw new RangeError('Batas slab tidak valid.');
 if(!Number.isSafeInteger(slotCadangan)||slotCadangan<0)throw new RangeError('Slot cadangan tidak valid.');
 if(!Array.isArray(ukuranCache)||!ukuranCache.length||ukuranCache.some(n=>!Number.isSafeInteger(n)||n<16||n>ukuranSlab||n%16!==0)||new Set(ukuranCache).size!==ukuranCache.length)throw new RangeError('Daftar ukuran cache harus unik, selaras 16 byte, dan berada dalam ukuran slab.');
 const caches=new Map(),slabAktif=new Map(),handle=new Map(),riwayat=new Map(),audit=[];let nomorSlab=1,nomorObjek=1,alokasi=0,pelepasan=0,ditolak=0,slabDibuat=0,slabDilepas=0;
 for(const size of [...ukuranCache].sort((a,b)=>a-b))caches.set(size,[]);
 const catat=(kode,data={})=>{audit.push({kode,waktu:new Date().toISOString(),...data});if(audit.length>3000)audit.shift();};
 function tolak(kode,pesan){ditolak++;catat(kode,{keputusan:'DITOLAK',pesan});return hasil([pesan],{kode});}
 function pilihCache(size){return [...caches.keys()].find(n=>n>=size)||null;}
 function buatSlab({pemilik,kelas,izin,ukuranObjek,tag}){
  const daftar=caches.get(ukuranObjek);if(daftar.length>=batasSlabPerCache)return {error:'BATAS_SLAB_TERLAMPAUI'};
  const jumlahSlot=Math.floor(ukuranSlab/ukuranObjek);
  if(jumlahSlot<1)return {error:'UKURAN_OBJEK_TERLALU_BESAR'};
  const batasSelaras=Math.max(...ukuranCache);\n  const backing=heap.alokasikan({pemilik,ukuranByte:ukuranSlab+batasSelaras-1,kelas,izin,tag:'slab:'+tag+':'+ukuranObjek});
  if(!backing.valid)return {error:'ALOKASI_HEAP_GAGAL',alasan:backing.errors?.join(' ')};
  const selisihSelaras=(ukuranObjek-(backing.blok.alamatFisik%ukuranObjek))%ukuranObjek;\n  const slab={id:'SLAB-'+nomorSlab++,pemilik:ownerKey(pemilik),kelas,izin:[...izin],ukuranObjek,jumlahSlot,offsetSelaras:selisihSelaras,backing:backing.blok,slot:Array.from({length:jumlahSlot},(_,i)=>({indeks:i,terpakai:false,handle:null,generasi:0})),status:'KOSONG'};
  daftar.push(slab);slabAktif.set(slab.id,slab);slabDibuat++;catat('SLAB_DIBUAT',{id:slab.id,ukuranObjek,jumlahSlot,pemilik:slab.pemilik});
  return {slab};
 }
 function perbaruiStatus(s){const used=s.slot.filter(x=>x.terpakai).length;s.status=used===0?'KOSONG':used===s.jumlahSlot?'PENUH':'SEBAGIAN';return used;}
 function cari(id,gen,pemilik){const h=handle.get(String(id??''));if(!h)return {error:riwayat.has(String(id))?'DOUBLE_FREE':'OBJEK_TIDAK_DITEMUKAN'};if(gen!==undefined&&gen!==h.generasi)return {error:'GENERASI_TIDAK_COCOK'};if(pemilik!==undefined&&ownerKey(pemilik)!==h.pemilik)return {error:'PEMILIK_TIDAK_COCOK'};return {handle:h};}
 function hapusSlab(s){
  const r=heap.lepaskan({id:s.backing.id,generasi:s.backing.generasi,pemilik:s.backing.pemilik});
  if(!r.valid)return {valid:false,errors:r.errors,kode:'PELEPASAN_HEAP_GAGAL'};
  const list=caches.get(s.ukuranObjek),i=list.indexOf(s);if(i>=0)list.splice(i,1);slabAktif.delete(s.id);slabDilepas++;catat('SLAB_DILEPAS',{id:s.id});return {valid:true};
 }
 return {
  alokasikan({pemilik,ukuranByte,kelas='kernel',izin=['baca','tulis'],tag='objek-kernel'}={}){
   if((typeof pemilik!=='string'&&!(Number.isSafeInteger(pemilik)&&pemilik>0))||String(pemilik).trim()==='')return tolak('PEMILIK_TIDAK_VALID','Pemilik objek wajib diisi.');
   if(!Number.isSafeInteger(ukuranByte)||ukuranByte<1)return tolak('UKURAN_TIDAK_VALID','Ukuran objek harus positif.');
   if(!['kernel','pengguna'].includes(kelas))return tolak('KELAS_TIDAK_VALID','Kelas objek tidak dikenal.');
   if(!Array.isArray(izin)||!izin.length||izin.some(x=>!['baca','tulis','eksekusi'].includes(x))||new Set(izin).size!==izin.length||(izin.includes('tulis')&&izin.includes('eksekusi')))return tolak('IZIN_TIDAK_VALID','Izin tidak valid atau melanggar W+X.');
   if(typeof tag!=='string'||tag.length>80)return tolak('TAG_TIDAK_VALID','Tag maksimal 80 karakter.');
   const ukuranObjek=pilihCache(ukuranByte);if(!ukuranObjek)return tolak('UKURAN_TIDAK_DIDUKUNG','Objek lebih besar daripada cache slab terbesar.');
   const owner=ownerKey(pemilik),list=caches.get(ukuranObjek);
   let s=list.find(x=>x.pemilik===owner&&x.kelas===kelas&&JSON.stringify(x.izin)===JSON.stringify(izin)&&x.slot.some(y=>!y.terpakai));
   if(!s){const made=buatSlab({pemilik,kelas,izin,ukuranObjek,tag});if(!made.slab)return tolak(made.error,made.alasan??'Tidak dapat membuat slab.');s=made.slab;}
   const slot=s.slot.find(x=>!x.terpakai);slot.terpakai=true;slot.generasi++;const id='OBJEK-'+nomorObjek++,gen=slot.generasi;
   slot.handle=id;const h={id,generasi:gen,slabId:s.id,indeksSlot:slot.indeks,ukuranByte,ukuranSlot:ukuranObjek,pemilik:owner,kelas,izin:[...izin],tag,status:'AKTIF'};
   handle.set(id,h);alokasi++;perbaruiStatus(s);catat('OBJEK_DIALOKASIKAN',{id,slab:s.id,indeksSlot:slot.indeks,ukuranByte,ukuranSlot:ukuranObjek});
   return hasil([],{objek:{...h,alamatFisik:s.backing.alamatFisik+s.offsetSelaras+slot.indeks*ukuranObjek}});
  },
  lepaskan({id,generasi,pemilik}={}){
   const found=cari(id,generasi,pemilik);if(found.error)return tolak(found.error,found.error==='DOUBLE_FREE'?'Objek sudah dilepas; double-free ditolak.':'Handle objek tidak valid.');
   const h=found.handle,s=slabAktif.get(h.slabId),slot=s?.slot[h.indeksSlot];
   if(!s||!slot||!slot.terpakai||slot.handle!==h.id)return tolak('STRUKTUR_SLAB_RUSAK','Slot objek tidak cocok dengan handle.');
   slot.terpakai=false;slot.handle=null;handle.delete(h.id);riwayat.set(h.id,{generasi:h.generasi,pemilik:h.pemilik,status:'DILEPAS'});pelepasan++;const used=perbaruiStatus(s);catat('OBJEK_DILEPAS',{id:h.id,slab:s.id,status:s.status});
   let slabDikembalikan=false;if(used===0){const r=hapusSlab(s);if(!r.valid)return r;slabDikembalikan=true;}
   return hasil([],{id:h.id,dilepas:true,slabDikembalikan});
  },
  akses({id,generasi,pemilik,offset=0,operasi='baca',mode}={}){
   const found=cari(id,generasi,pemilik);if(found.error)return tolak(found.error,'Objek tidak dapat diakses.');
   const h=found.handle;if(!Number.isSafeInteger(offset)||offset<0||offset>=h.ukuranByte)return tolak('OFFSET_DI_LUAR_BATAS','Offset melebihi ukuran permintaan objek.');
   const s=slabAktif.get(h.slabId);if(!s)return tolak('SLAB_TIDAK_DITEMUKAN','Slab objek tidak tersedia.');
   const r=heap.akses({id:s.backing.id,generasi:s.backing.generasi,pemilik:h.pemilik,offset:s.offsetSelaras+h.indeksSlot*s.ukuranObjek+offset,operasi,mode:mode??(h.kelas==='kernel'?'kernel':'pengguna')});
   if(!r.valid)return hasil(r.errors,{kode:r.kode??'AKSES_DITOLAK'});
   return hasil([],{diizinkan:true,id:h.id,alamatFisik:s.backing.alamatFisik+s.offsetSelaras+h.indeksSlot*s.ukuranObjek+offset});
  },
  statistik(){const slabs=[...slabAktif.values()],slots=slabs.flatMap(s=>s.slot);return {jumlahCache:caches.size,jumlahSlab:slabs.length,slabKosong:slabs.filter(s=>s.status==='KOSONG').length,slabSebagian:slabs.filter(s=>s.status==='SEBAGIAN').length,slabPenuh:slabs.filter(s=>s.status==='PENUH').length,jumlahObjekAktif:handle.size,slotTerpakai:slots.filter(s=>s.terpakai).length,slotBebas:slots.filter(s=>!s.terpakai).length,alokasiBerhasil:alokasi,pelepasanBerhasil:pelepasan,slabDibuat,slabDilepas,ditolak};},
  inspeksi(){return [...slabAktif.values()].map(s=>({id:s.id,pemilik:s.pemilik,kelas:s.kelas,ukuranObjek:s.ukuranObjek,jumlahSlot:s.jumlahSlot,status:s.status,slot:s.slot.map(x=>({indeks:x.indeks,status:x.terpakai?'TERPAKAI':'KOSONG',handle:x.handle}))}));},
  verifikasi(){const e=[];for(const s of slabAktif.values()){if(s.slot.length!==s.jumlahSlot)e.push('Jumlah slot tidak cocok: '+s.id);for(const x of s.slot){if(x.terpakai&&!handle.has(x.handle))e.push('Handle slot aktif hilang: '+s.id+'/'+x.indeks);if(!x.terpakai&&x.handle!==null)e.push('Slot kosong masih menyimpan handle: '+s.id+'/'+x.indeks);}const used=s.slot.filter(x=>x.terpakai).length,expected=used===0?'KOSONG':used===s.jumlahSlot?'PENUH':'SEBAGIAN';if(s.status!==expected)e.push('Status slab tidak cocok: '+s.id);if(s.offsetSelaras<0||s.offsetSelaras>=s.ukuranObjek)e.push('Offset alignment tidak valid: '+s.id);if((s.backing.alamatFisik+s.offsetSelaras)%s.ukuranObjek!==0)e.push('Alamat dasar slab tidak selaras: '+s.id);if(s.offsetSelaras+s.jumlahSlot*s.ukuranObjek>s.backing.ukuranByte)e.push('Kapasitas backing slab terlampaui: '+s.id);}for(const h of handle.values()){const s=slabAktif.get(h.slabId),slot=s?.slot[h.indeksSlot];if(!slot||slot.handle!==h.id||!slot.terpakai)e.push('Handle tidak menunjuk slot aktif: '+h.id);}return hasil(e,{jumlahSlab:slabAktif.size,jumlahObjek:handle.size});},
  ambilAudit({batas=100}={}){if(!Number.isSafeInteger(batas)||batas<1||batas>3000)return hasil(['Batas audit tidak valid.']);return hasil([],{audit:structuredClone(audit.slice(-batas))});},
  daftarUkuranCache(){return [...caches.keys()];},
  batasImplementasi(){return ['Slab, cache, dan slot adalah metadata perangkat lunak di atas Kernel Heap Phase 18; belum ada akses pointer atau byte RAM native.','Slot kosong dilepas bersama slab ketika seluruh objek di slab telah dilepas; kebijakan retensi slab kosong belum diaktifkan.','Belum ada locking SMP, interrupt-safe allocator, per-CPU cache, constructor/destructor objek native, atau sanitasi byte memori.'];}
 };
}
