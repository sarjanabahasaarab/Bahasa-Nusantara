const UKURAN_HALAMAN=4096;
const MAKS_VIRTUAL=(1n<<47n)-1n;
const ARSITEKTUR=new Set(['x86_64','aarch64']);
const OPERASI=new Set(['baca','tulis','eksekusi']);
const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
function alamatBigInt(nilai){
 try {
  if(typeof nilai==='bigint') return nilai;
  if(typeof nilai==='number'&&Number.isSafeInteger(nilai)&&nilai>=0) return BigInt(nilai);
  if(typeof nilai==='string'&&/^(0x[0-9a-f]+|[0-9]+)$/i.test(nilai)) return BigInt(nilai);
 } catch {}
 return null;
}
export function indeksHalaman(nilai){
 const alamat=alamatBigInt(nilai);
 if(alamat===null||alamat<0n||alamat>MAKS_VIRTUAL)return {valid:false,errors:['Alamat virtual bukan alamat kanonis 48-bit bagian bawah.']};
 return {valid:true,alamatVirtual:alamat.toString(),indeks:[39n,30n,21n,12n].map(s=>Number((alamat>>s)&511n)),offset:Number(alamat&4095n)};
}
function kunci(pid,vpn){return pid+':'+vpn;}
function izinCukup(m,operasi,mode){return m.izin.includes(operasi)&&!(m.ruang==='kernel'&&mode!=='kernel');}
export function buatPengelolaVMM({isolasiMemori}={}){
 if(!isolasiMemori||typeof isolasiMemori.ambil!=='function'||typeof isolasiMemori.petakan!=='function')throw new TypeError('Pengelola isolasi memori Fase 13 wajib tersedia.');
 const tabel=new Map(),tlb=new Map();let nomorAkar=1,hit=0,meleset=0,invalidasi=0,penolakan=0;
 function ruang(pid){let r=isolasiMemori.ambil(pid);if(!r.valid&&typeof isolasiMemori.buatRuang==='function')r=isolasiMemori.buatRuang(pid);return r.valid?r.ruang:null;}
 function invalidasiPid(pid){for(const k of [...tlb.keys()])if(k.startsWith(pid+':')){tlb.delete(k);invalidasi++;}}
 function buatPohon(pid,r){
  const pohon=new Map();let jumlahDaun=0,jumlahTabel=1;
  for(const m of r.pemetaan){
   if(m.alamatVirtual%UKURAN_HALAMAN||m.alamatFisik%UKURAN_HALAMAN||m.ukuran%UKURAN_HALAMAN)return hasil(['Pemetaan sumber tidak selaras halaman.']);
   for(let n=0;n<m.jumlahHalaman;n++){
    const va=BigInt(m.alamatVirtual+n*UKURAN_HALAMAN),ix=indeksHalaman(va);
    if(!ix.valid)return hasil(ix.errors);
    let node=pohon;
    for(let level=0;level<3;level++){
     const i=ix.indeks[level];
     if(!node.has(i)){node.set(i,new Map());jumlahTabel++;}
     const next=node.get(i);if(!(next instanceof Map))return hasil(['Konflik struktur tabel halaman.']);node=next;
    }
    const leafIndex=ix.indeks[3];
    if(node.has(leafIndex))return hasil(['Entri halaman virtual duplikat.']);
    node.set(leafIndex,{pid,idPemetaan:m.id,vpn:va>>12n,alamatVirtual:va,alamatFisik:BigInt(m.alamatFisik+n*UKURAN_HALAMAN),izin:[...m.izin],ruang:m.ruang,jenis:m.jenis});
    jumlahDaun++;
   }
  }
  return hasil([],{pohon,jumlahDaun,jumlahTabel});
 }
 function sinkronkan(pid){
  const r=ruang(pid);if(!r)return hasil(['Ruang alamat proses tidak ditemukan.']);
  if(!ARSITEKTUR.has(r.arsitektur))return hasil(['Arsitektur proses tidak didukung.']);
  const b=buatPohon(pid,r);if(!b.valid)return b;
  const lama=tabel.get(pid);
  tabel.set(pid,{pid,arsitektur:r.arsitektur,tingkat:4,entriPerTingkat:512,ukuranHalaman:UKURAN_HALAMAN,rootId:lama?.rootId??'VMM-ROOT-'+nomorAkar++,pohon:b.pohon,jumlahDaun:b.jumlahDaun,jumlahTabel:b.jumlahTabel});
  invalidasiPid(pid);
  return hasil([],{pid,arsitektur:r.arsitektur,rootId:tabel.get(pid).rootId,jumlahDaun:b.jumlahDaun,jumlahTabel:b.jumlahTabel});
 }
 function cari(pid,alamat){
  const ix=indeksHalaman(alamat);if(!ix.valid)return ix;
  const t=tabel.get(pid);if(!t)return hasil(['Tabel halaman proses belum dibangun.']);
  let node=t.pohon;
  for(let level=0;level<4;level++){
   const next=node.get(ix.indeks[level]);
   if(next===undefined)return hasil(['Alamat virtual tidak dipetakan.']);
   if(level===3){if(next instanceof Map)return hasil(['Struktur leaf tidak sah.']);return hasil([],{leaf:next,offset:ix.offset,indeks:ix.indeks});}
   if(!(next instanceof Map))return hasil(['Struktur tabel halaman tidak sah.']);node=next;
  }
  return hasil(['Entri halaman tidak ditemukan.']);
 }
 return {
  buatTabel(pid){return sinkronkan(pid);},
  sinkronkan,
  petakan(pid,input){const r=isolasiMemori.petakan(pid,input);if(!r.valid)return r;const s=sinkronkan(pid);if(!s.valid){isolasiMemori.lepaskan(pid,r.pemetaan.id);sinkronkan(pid);return s;}return hasil([],{pemetaan:r.pemetaan,tabel:s});},
  petakanOtomatis(pid,input){const r=isolasiMemori.petakanOtomatis(pid,input);if(!r.valid)return r;const s=sinkronkan(pid);if(!s.valid){isolasiMemori.lepaskan(pid,r.pemetaan.id);sinkronkan(pid);return s;}return hasil([],{pemetaan:r.pemetaan,tabel:s});},
  hapus(pid,id){const r=isolasiMemori.lepaskan(pid,id);if(!r.valid)return r;const s=sinkronkan(pid);return s.valid?hasil([],{id,tabel:s}):s;},
  ubahIzin(pid,id,izin){const r=isolasiMemori.ubahIzin(pid,id,izin);if(!r.valid)return r;const s=sinkronkan(pid);return s.valid?hasil([],{pemetaan:r.pemetaan,tabel:s}):s;},
  terjemahkan(pid,alamat,{operasi='baca',mode='pengguna'}={}){
   const va=alamatBigInt(alamat);
   if(va===null||!OPERASI.has(operasi)||!['pengguna','kernel'].includes(mode)){penolakan++;return hasil(['Alamat, operasi, atau mode tidak valid.']);}
   const ix=indeksHalaman(va);if(!ix.valid){penolakan++;return ix;}
   const vpn=va>>12n,k=kunci(pid,vpn);let leaf=tlb.get(k);
   if(leaf){hit++;}else{meleset++;const w=cari(pid,va);if(!w.valid){penolakan++;return w;}leaf=w.leaf;tlb.set(k,leaf);}
   if(!izinCukup(leaf,operasi,mode)){penolakan++;return hasil(['Akses ditolak oleh izin halaman atau perlindungan kernel.'],{diizinkan:false,pid,operasi});}
   if(va>BigInt(Number.MAX_SAFE_INTEGER)){penolakan++;return hasil(['Alamat melampaui rentang aman API isolasi Fase 13.']);}
   const pemeriksaan=isolasiMemori.periksaAkses({pidPeminta:pid,pidTarget:pid,alamat:Number(va),operasi,mode});
   if(!pemeriksaan.diizinkan){penolakan++;return hasil(pemeriksaan.errors??['Proses tidak aktif atau akses ditolak oleh isolasi Fase 13.'],{diizinkan:false,pid,alasan:pemeriksaan.alasan??'ISOLASI_DITOLAK'});}
   const fisik=leaf.alamatFisik+BigInt(ix.offset),fisikHasil=fisik<=BigInt(Number.MAX_SAFE_INTEGER)?Number(fisik):'0x'+fisik.toString(16);
   return hasil([],{diizinkan:true,pid,arsitektur:tabel.get(pid).arsitektur,alamatVirtual:va.toString(),alamatFisik:fisikHasil,offset:ix.offset,indeks:ix.indeks,izin:[...leaf.izin],pemetaanId:leaf.idPemetaan,asal:leaf.ruang,cacheTLB:leaf===tlb.get(k)?'tersedia':'baru'});
  },
  ambil(pid){const t=tabel.get(pid);if(!t)return hasil(['Tabel halaman belum dibuat.']);return hasil([],{pid,arsitektur:t.arsitektur,tingkat:t.tingkat,entriPerTingkat:t.entriPerTingkat,ukuranHalaman:t.ukuranHalaman,rootId:t.rootId,jumlahDaun:t.jumlahDaun,jumlahTabel:t.jumlahTabel});},
  verifikasi(){const errors=[];for(const [pid,t] of tabel){const r=ruang(pid);if(!r){errors.push('Ruang alamat PID '+pid+' tidak ditemukan.');continue;}const b=buatPohon(pid,r);if(!b.valid)errors.push(...b.errors);else if(b.jumlahDaun!==t.jumlahDaun)errors.push('Jumlah leaf PID '+pid+' tidak sinkron.');if(t.tingkat!==4||t.entriPerTingkat!==512)errors.push('Geometri tabel halaman tidak konsisten.');}return hasil(errors,{jumlahProses:tabel.size,jumlahDaun:[...tabel.values()].reduce((n,t)=>n+t.jumlahDaun,0)});},
  statistik(){return {jumlahProses:tabel.size,jumlahDaun:[...tabel.values()].reduce((n,t)=>n+t.jumlahDaun,0),jumlahEntriTLB:tlb.size,hitTLB:hit,melesetTLB:meleset,invalidasiTLB:invalidasi,penolakanAkses:penolakan};},
  batasImplementasi(){return ['Struktur empat tingkat x86_64/AArch64 adalah model perangkat lunak dengan halaman 4 KiB dan indeks 9-bit.','Alamat virtual yang diterima saat ini dibatasi ke rentang kanonis 48-bit bagian bawah.','TLB adalah cache simulasi; belum ada TLB CPU, MMU, CR3, TTBR, page fault, atau invalidasi perangkat keras.','Entri tabel halaman tidak dialokasikan sebagai halaman fisik dan tidak dipasang ke CPU.','Belum mendukung huge page, LA57, konfigurasi granule ARM selain model 4 KiB, copy-on-write, swapping, atau DMA protection.'];}
 };
}
