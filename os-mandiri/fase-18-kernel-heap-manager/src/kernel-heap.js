const SELARAS=16,HEADER=32,IZIN=new Set(['baca','tulis','eksekusi']);
const selaraskan=n=>Math.ceil(n/SELARAS)*SELARAS;
const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
export function buatPengelolaHeapKernel({keamanan,ukuranHalaman=4096,halamanAwal=1,batasHalamanPerArena=256,batasArena=128}={}){
 if(!keamanan||typeof keamanan.alokasikan!=='function'||typeof keamanan.lepaskan!=='function'||typeof keamanan.akses!=='function')throw new TypeError('Pengelola keamanan alokasi Fase 17 wajib tersedia.');
 for(const [nama,n] of Object.entries({ukuranHalaman,halamanAwal,batasHalamanPerArena,batasArena}))if(!Number.isSafeInteger(n)||n<1)throw new RangeError(nama+' harus bilangan bulat positif.');
 if(ukuranHalaman%SELARAS!==0||HEADER%SELARAS!==0)throw new RangeError('Ukuran halaman dan header harus selaras 16 byte.');
 const arena=new Map(),handle=new Map(),riwayat=new Map(),audit=[];let nomorArena=1,nomorHandle=1,alokasi=0,pelepasan=0,arenaDibuat=0,arenaDilepas=0,ditolak=0;
 const catat=(kode,data={})=>{audit.push({kode,waktu:new Date().toISOString(),...data});if(audit.length>2000)audit.shift();};
 const ownerKey=x=>String(x);
 function tolak(kode,pesan){ditolak++;catat(kode,{keputusan:'DITOLAK',pesan});return hasil([pesan],{kode});}
 function cocokIzin(izin){return Array.isArray(izin)&&izin.length>0&&izin.every(x=>IZIN.has(x))&&new Set(izin).size===izin.length&&!(izin.includes('tulis')&&izin.includes('eksekusi'));}
 function buatArena({pemilik,kelas,izin,minByte,tag}){
  if(arena.size>=batasArena)return {error:'BATAS_ARENA_TERLAMPAUI'};
  const jumlahHalaman=Math.max(halamanAwal,Math.ceil((minByte+HEADER)/ukuranHalaman));
  if(jumlahHalaman>batasHalamanPerArena)return {error:'UKURAN_ALOKASI_TERLALU_BESAR'};
  const a=keamanan.alokasikan({pemilik,kelas,jumlahHalaman,izin,tag:'heap-kernel:'+tag});
  if(!a.valid)return {error:'ALOKASI_FISIK_GAGAL',alasan:a.errors?.join(' ')};
  const backing=a.blok,id='ARENA-'+nomorArena++;
  const x={id,pemilik:ownerKey(pemilik),kelas,izin:[...izin],backing,kapasitas:jumlahHalaman*ukuranHalaman,blok:[{offset:0,total:jumlahHalaman*ukuranHalaman,free:true,handle:null}]};
  arena.set(id,x);arenaDibuat++;catat('ARENA_DIBUAT',{id,pemilik:x.pemilik,jumlahHalaman});
  return {arena:x};
 }
 function gabung(x){
  for(let i=0;i<x.blok.length-1;){const a=x.blok[i],b=x.blok[i+1];if(a.free&&b.free){a.total+=b.total;x.blok.splice(i+1,1);}else i++;}
 }
 function cariHandle(id,gen,pemilik){
  const x=handle.get(String(id??''));if(!x)return {error:riwayat.has(String(id))?'DOUBLE_FREE':'HANDLE_TIDAK_DITEMUKAN'};
  if(gen!==undefined&&gen!==x.generasi)return {error:'GENERASI_TIDAK_COCOK'};
  if(pemilik!==undefined&&ownerKey(pemilik)!==x.pemilik)return {error:'PEMILIK_TIDAK_COCOK'};
  return {handle:x};
 }
 function lepasArena(x){
  const r=keamanan.lepaskan({id:x.backing.id,generasi:x.backing.generasi,pemilik:x.backing.pemilik});
  if(!r.valid)return {valid:false,errors:r.errors,kode:'PELEPASAN_ARENA_GAGAL'};
  arena.delete(x.id);arenaDilepas++;catat('ARENA_DILEPAS',{id:x.id});return {valid:true};
 }
 return {
  alokasikan({pemilik,ukuranByte,kelas='kernel',izin=['baca','tulis'],tag='alokasi-heap'}={}){
   if((typeof pemilik!=='string'&&!(Number.isSafeInteger(pemilik)&&pemilik>0))||String(pemilik).trim()==='')return tolak('PEMILIK_TIDAK_VALID','Pemilik heap wajib diisi.');
   if(!Number.isSafeInteger(ukuranByte)||ukuranByte<1)return tolak('UKURAN_TIDAK_VALID','Ukuran alokasi harus bilangan byte positif.');
   if(!['kernel','pengguna'].includes(kelas))return tolak('KELAS_TIDAK_VALID','Kelas heap tidak dikenal.');
   if(!cocokIzin(izin))return tolak('IZIN_TIDAK_VALID','Izin heap tidak valid atau melanggar W+X.');
   if(typeof tag!=='string'||tag.length>80)return tolak('TAG_TIDAK_VALID','Tag maksimal 80 karakter.');
   const perlu=HEADER+selaraskan(ukuranByte),owner=ownerKey(pemilik);
   let x=[...arena.values()].find(a=>a.pemilik===owner&&a.kelas===kelas&&JSON.stringify(a.izin)===JSON.stringify(izin)&&a.blok.some(z=>z.free&&z.total>=perlu));
   if(!x){const baru=buatArena({pemilik,kelas,izin,minByte:perlu,tag});if(!baru.arena)return tolak(baru.error,baru.alasan??'Tidak dapat menyediakan arena heap.');x=baru.arena;}
   const i=x.blok.findIndex(z=>z.free&&z.total>=perlu),z=x.blok[i],sisa=z.total-perlu;
   if(sisa>=HEADER+SELARAS)x.blok.splice(i,1,{offset:z.offset,total:perlu,free:false,handle:null},{offset:z.offset+perlu,total:sisa,free:true,handle:null});
   else {z.free=false;}
   const aktif=x.blok[i],id='HEAP-'+nomorHandle++,gen=nomorHandle;
   aktif.handle=id;const h={id,generasi:gen,arenaId:x.id,offset:aktif.offset,ukuranByte,ukuranCadangan:aktif.total-HEADER,pemilik:owner,kelas,izin:[...izin],tag,status:'AKTIF'};
   handle.set(id,h);alokasi++;catat('HEAP_ALOKASI',{id,arena:x.id,pemilik:owner,ukuranByte});
   return hasil([],{blok:{...h,alamatFisik:x.backing.alamatDasar+aktif.offset+HEADER}});
  },
  lepaskan({id,generasi,pemilik}={}){
   const found=cariHandle(id,generasi,pemilik);if(found.error)return tolak(found.error,found.error==='DOUBLE_FREE'?'Blok heap sudah dilepas.':'Handle heap tidak valid.');
   const h=found.handle,x=arena.get(h.arenaId),z=x?.blok.find(b=>b.handle===h.id&&!b.free);
   if(!x||!z)return tolak('STRUKTUR_HEAP_RUSAK','Blok tidak ditemukan di arena asal.');
   z.free=true;z.handle=null;handle.delete(h.id);riwayat.set(h.id,{generasi:h.generasi,pemilik:h.pemilik,status:'DILEPAS'});pelepasan++;gabung(x);catat('HEAP_LEPAS',{id:h.id,arena:x.id});
   const seluruhKosong=x.blok.length===1&&x.blok[0].free;
   if(seluruhKosong){const r=lepasArena(x);if(!r.valid)return r;}
   return hasil([],{id:h.id,dilepas:true,arenaDikembalikan:seluruhKosong});
  },
  akses({id,generasi,pemilik,offset=0,operasi='baca',mode}={}){
   const found=cariHandle(id,generasi,pemilik);if(found.error)return tolak(found.error,'Handle heap tidak dapat diakses.');
   const h=found.handle;if(!Number.isSafeInteger(offset)||offset<0||offset>=h.ukuranByte)return tolak('OFFSET_DI_LUAR_BATAS','Offset berada di luar ukuran permintaan.');
   const x=arena.get(h.arenaId);if(!x)return tolak('ARENA_TIDAK_DITEMUKAN','Arena heap sudah tidak tersedia.');
   const r=keamanan.akses({id:x.backing.id,generasi:x.backing.generasi,pemilik:h.pemilik,offset:h.offset+HEADER+offset,operasi,mode:mode??(h.kelas==='kernel'?'kernel':'pengguna')});
   if(!r.valid)return hasil(r.errors,{kode:r.kode??'AKSES_DITOLAK'});
   return hasil([],{diizinkan:true,id:h.id,offset,alamatFisik:x.backing.alamatDasar+h.offset+HEADER+offset});
  },
  statistik(){
   const blok=[...arena.values()].flatMap(x=>x.blok),aktif=blok.filter(x=>!x.free),bebas=blok.filter(x=>x.free);
   return {jumlahArena:arena.size,jumlahAlokasiAktif:handle.size,alokasiBerhasil:alokasi,pelepasanBerhasil:pelepasan,arenaDibuat,arenaDilepas,blokTerpakai:aktif.length,blokBebas:bebas.length,byteTerpakai:aktif.reduce((n,x)=>n+x.total,0),byteBebas:bebas.reduce((n,x)=>n+x.total,0),ditolak};
  },
  inspeksi(){return [...arena.values()].map(x=>({id:x.id,pemilik:x.pemilik,kelas:x.kelas,kapasitas:x.kapasitas,blok:x.blok.map(z=>({offset:z.offset,total:z.total,status:z.free?'BEBAS':'TERPAKAI',handle:z.handle}))}));},
  verifikasi(){
   const e=[];for(const x of arena.values()){let akhir=0;for(const z of x.blok){if(z.offset!==akhir)e.push('Celah atau tumpang tindih pada '+x.id);if(!Number.isSafeInteger(z.total)||z.total<=0)e.push('Ukuran blok tidak valid pada '+x.id);if(z.free&&z.handle)e.push('Blok bebas memiliki handle pada '+x.id);if(!z.free&&!handle.has(z.handle))e.push('Handle blok aktif hilang pada '+x.id);akhir=z.offset+z.total;}if(akhir!==x.kapasitas)e.push('Kapasitas arena tidak cocok pada '+x.id);for(let i=1;i<x.blok.length;i++)if(x.blok[i-1].free&&x.blok[i].free)e.push('Blok bebas belum digabung pada '+x.id);}
   for(const h of handle.values())if(!arena.has(h.arenaId))e.push('Handle menunjuk arena yang tidak ada: '+h.id);
   return hasil(e,{jumlahArena:arena.size,jumlahHandle:handle.size});
  },
  ambilAudit({batas=100}={}){if(!Number.isSafeInteger(batas)||batas<1||batas>2000)return hasil(['Batas audit tidak valid.']);return hasil([],{audit:structuredClone(audit.slice(-batas))});},
  batasImplementasi(){return ['Heap ini mengelola rentang alamat fisik hasil allocator Fase 5 dan metadata blok di JavaScript; belum menyediakan pointer atau byte RAM native.','Header blok, alignment, pemisahan, dan penggabungan adalah metadata simulasi.','Belum ada slab allocator, buddy allocator, guard page MMU, interrupt safety, atau sinkronisasi SMP.'];}
 };
}
