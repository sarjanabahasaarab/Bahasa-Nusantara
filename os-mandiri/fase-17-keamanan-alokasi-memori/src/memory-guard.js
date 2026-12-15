const OPERASI=new Set(['baca','tulis','eksekusi']);
const IZIN=new Set(['baca','tulis','eksekusi']);
const HASIL=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const objek=x=>x!==null&&typeof x==='object'&&!Array.isArray(x);
const salin=x=>structuredClone(x);
export function buatPengelolaKeamananAlokasi({allocator,ukuranHalaman=4096,batasHalamanPerPemilik=65536,kapasitasAudit=2000,isiPenandaBebas='0xDD'}={}){
 if(!allocator||typeof allocator.alokasikan!=='function'||typeof allocator.lepaskan!=='function')throw new TypeError('Allocator Fase 5 wajib menyediakan alokasikan dan lepaskan.');
 if(!Number.isSafeInteger(ukuranHalaman)||ukuranHalaman<1)throw new RangeError('Ukuran halaman tidak valid.');
 if(!Number.isSafeInteger(batasHalamanPerPemilik)||batasHalamanPerPemilik<1)throw new RangeError('Batas halaman pemilik tidak valid.');
 if(!Number.isSafeInteger(kapasitasAudit)||kapasitasAudit<1)throw new RangeError('Kapasitas audit tidak valid.');
 const aktif=new Map(),riwayat=new Map(),audit=[];let urut=1,generasi=1,alokasiBerhasil=0,pelepasanBerhasil=0,ditolak=0,doubleFree=0,useAfterFree=0,kegagalanAllocator=0;
 const kunciPemilik=x=>String(x);
 function catat(kode,keputusan,detail,extra={}){audit.push({id:urut++,waktu:new Date().toISOString(),kode,keputusan,detail,...extra});if(audit.length>kapasitasAudit)audit.shift();}
 function tolak(kode,pesan,extra={}){ditolak++;if(kode==='DOUBLE_FREE')doubleFree++;if(kode==='USE_AFTER_FREE')useAfterFree++;catat(kode,'DITOLAK',pesan,extra);return HASIL([pesan],{kode,...extra});}
 function hitungPemilik(owner){return [...aktif.values()].filter(x=>x.pemilik===owner).reduce((n,x)=>n+x.jumlahHalaman,0);}
 function bentuk(x){return {id:x.id,generasi:x.generasi,pemilik:x.pemilik,kelas:x.kelas,alamatDasar:x.alamatDasar,jumlahHalaman:x.jumlahHalaman,ukuranByte:x.ukuranByte,izin:[...x.izin],tag:x.tag,status:x.status,canaryAwal:x.canaryAwal,canaryAkhir:x.canaryAkhir};}
 function ambil(id){return aktif.get(String(id))??null;}
 function verifikasi(){
  const e=[],rentang=[];
  for(const x of aktif.values()){
   if(x.status!=='AKTIF')e.push('Blok aktif '+x.id+' memiliki status tidak konsisten.');
   if(x.alamatDasar%ukuranHalaman!==0||x.jumlahHalaman<1)e.push('Blok '+x.id+' tidak selaras halaman.');
   if(x.izin.includes('tulis')&&x.izin.includes('eksekusi'))e.push('Blok '+x.id+' melanggar W^X.');
   if(x.canaryAwal!==x.canaryDiharapkan||x.canaryAkhir!==x.canaryDiharapkan)e.push('Canary blok '+x.id+' berubah.');
   rentang.push([x.alamatDasar,x.alamatDasar+x.ukuranByte,x.id]);
  }
  rentang.sort((a,b)=>a[0]-b[0]);for(let i=1;i<rentang.length;i++)if(rentang[i][0]<rentang[i-1][1])e.push('Blok fisik '+rentang[i-1][2]+' dan '+rentang[i][2]+' bertumpang tindih.');
  for(const [owner,n] of new Map([...aktif.values()].map(x=>[x.pemilik,hitungPemilik(x.pemilik)])))if(n>batasHalamanPerPemilik)e.push('Kuota pemilik '+owner+' terlampaui.');
  return HASIL(e,{jumlahBlokAktif:aktif.size,halamanAktif:[...aktif.values()].reduce((n,x)=>n+x.jumlahHalaman,0)});
 }
 return {
  alokasikan({pemilik,kelas='pengguna',jumlahHalaman=1,izin=['baca','tulis'],tag=''}={}){
   if((typeof pemilik!=='string'&&!(Number.isSafeInteger(pemilik)&&pemilik>0))||String(pemilik).trim()==='')return tolak('PEMILIK_TIDAK_VALID','Identitas pemilik alokasi wajib diisi.');
   if(!['kernel','pengguna'].includes(kelas))return tolak('KELAS_TIDAK_VALID','Kelas alokasi harus kernel atau pengguna.');
   if(!Number.isSafeInteger(jumlahHalaman)||jumlahHalaman<1||jumlahHalaman>65536)return tolak('JUMLAH_HALAMAN_TIDAK_VALID','Jumlah halaman harus 1–65536.');
   if(!Array.isArray(izin)||izin.length===0||izin.some(x=>!IZIN.has(x))||new Set(izin).size!==izin.length)return tolak('IZIN_TIDAK_VALID','Daftar izin alokasi tidak valid.');
   if(izin.includes('tulis')&&izin.includes('eksekusi'))return tolak('W_X_DILARANG','Alokasi writable-executable (W+X) dilarang.');
   if(typeof tag!=='string'||tag.length>80)return tolak('TAG_TIDAK_VALID','Tag alokasi maksimal 80 karakter.');
   const owner=kunciPemilik(pemilik),terpakai=hitungPemilik(owner);
   if(terpakai+jumlahHalaman>batasHalamanPerPemilik)return tolak('KUOTA_TERLAMPAUI','Alokasi melampaui kuota halaman pemilik.',{pemilik:owner,terpakai,diminta:jumlahHalaman});
   const a=allocator.alokasikan(jumlahHalaman);if(!a.berhasil){kegagalanAllocator++;catat('ALOKATOR_GAGAL','DITOLAK',a.alasan??'Alokasi fisik gagal.');return HASIL([a.alasan??'Alokasi fisik gagal.'],{kode:'ALOKATOR_GAGAL'});}
   const id='MEM-'+generasi++,canary='CANARY-'+id;
   const x={id,generasi:generasi-1,pemilik:owner,kelas,alamatDasar:a.alamatDasar,jumlahHalaman,ukuranByte:jumlahHalaman*ukuranHalaman,izin:[...izin],tag,status:'AKTIF',canaryDiharapkan:canary,canaryAwal:canary,canaryAkhir:canary,penandaBebas:null};
   aktif.set(id,x);alokasiBerhasil++;catat('ALOKASI_BERHASIL','DIIZINKAN','Blok memori dialokasikan.',{id,pemilik:owner,kelas,jumlahHalaman});
   return HASIL([],{blok:bentuk(x)});
  },
  akses({id,generasi:gen,pemilik,offset=0,operasi='baca',mode='pengguna'}={}){
   const key=String(id??''),x=ambil(key);
   if(!x){const lama=riwayat.get(key);return tolak(lama?'USE_AFTER_FREE':'BLOK_TIDAK_DITEMUKAN',lama?'Akses ditolak: blok sudah dilepas (use-after-free).':'Blok alokasi tidak ditemukan.',{id:key});}
   if(gen!==undefined&&gen!==x.generasi)return tolak('GENERASI_TIDAK_COCOK','Handle berasal dari generasi alokasi yang berbeda.',{id:key});
   if(pemilik!==undefined&&kunciPemilik(pemilik)!==x.pemilik)return tolak('PEMILIK_TIDAK_COCOK','Pemilik tidak berhak mengakses blok ini.',{id:key});
   if(!Number.isSafeInteger(offset)||offset<0||offset>=x.ukuranByte)return tolak('OFFSET_DI_LUAR_BATAS','Offset berada di luar rentang alokasi.',{id:key,offset});
   if(!OPERASI.has(operasi)||!['pengguna','kernel'].includes(mode))return tolak('OPERASI_TIDAK_VALID','Operasi atau mode akses tidak valid.',{id:key});
   if(x.kelas==='kernel'&&mode!=='kernel')return tolak('PROTEKSI_MEMORI_KERNEL','Mode pengguna tidak boleh mengakses alokasi kernel.',{id:key});
   if(x.pemilik!==kunciPemilik(pemilik??x.pemilik)&&x.kelas!=='kernel')return tolak('ISOLASI_PEMILIK','Akses lintas pemilik ditolak.',{id:key});
   if(!x.izin.includes(operasi))return tolak('IZIN_DITOLAK','Operasi tidak diizinkan pada blok ini.',{id:key,operasi});
   if(x.canaryAwal!==x.canaryDiharapkan||x.canaryAkhir!==x.canaryDiharapkan)return tolak('CANARY_RUSAK','Canary penjaga berubah; blok dikarantina.',{id:key});
   catat('AKSES_BERHASIL','DIIZINKAN','Akses melewati pemeriksaan kebijakan.',{id:key,operasi,offset});
   return HASIL([],{diizinkan:true,id:key,offset,operasi,alamatFisik:x.alamatDasar+Math.floor(offset/ukuranHalaman)*ukuranHalaman+(offset%ukuranHalaman)});
  },
  lepaskan({id,generasi:gen,pemilik}={}){
   const key=String(id??''),x=ambil(key);
   if(!x){const lama=riwayat.get(key);return tolak(lama?'DOUBLE_FREE':'BLOK_TIDAK_DITEMUKAN',lama?'Blok sudah dilepas; double-free ditolak.':'Blok alokasi tidak ditemukan.',{id:key});}
   if(gen!==undefined&&gen!==x.generasi)return tolak('GENERASI_TIDAK_COCOK','Handle pelepasan tidak cocok dengan generasi alokasi.',{id:key});
   if(pemilik!==undefined&&kunciPemilik(pemilik)!==x.pemilik)return tolak('PEMILIK_TIDAK_COCOK','Pemilik tidak berhak melepas blok ini.',{id:key});
   if(x.canaryAwal!==x.canaryDiharapkan||x.canaryAkhir!==x.canaryDiharapkan)return tolak('CANARY_RUSAK','Canary rusak; blok tidak dilepas otomatis.',{id:key});
   const r=allocator.lepaskan(x.alamatDasar,x.jumlahHalaman);if(!r.berhasil)return tolak('PELEPASAN_ALLOCATOR_GAGAL',r.alasan??'Allocator gagal melepas blok.',{id:key});
   aktif.delete(key);x.status='DILEPAS';x.penandaBebas=isiPenandaBebas;riwayat.set(key,{id:key,generasi:x.generasi,pemilik:x.pemilik,status:'DILEPAS',penandaBebas:isiPenandaBebas,waktu:new Date().toISOString()});
   pelepasanBerhasil++;catat('PELEPASAN_BERHASIL','DIIZINKAN','Blok dilepas dan ditandai bebas pada metadata.',{id:key,pemilik:x.pemilik,jumlahHalaman:x.jumlahHalaman});
   return HASIL([],{id:key,halamanDilepas:x.jumlahHalaman,penandaBebas:isiPenandaBebas});
  },
  ubahIzin({id,generasi:gen,pemilik,izin}={}){
   const x=ambil(String(id??''));if(!x)return tolak(riwayat.has(String(id))?'USE_AFTER_FREE':'BLOK_TIDAK_DITEMUKAN','Blok tidak aktif.');
   if(gen!==undefined&&gen!==x.generasi)return tolak('GENERASI_TIDAK_COCOK','Generasi handle tidak cocok.');
   if(pemilik!==undefined&&kunciPemilik(pemilik)!==x.pemilik)return tolak('PEMILIK_TIDAK_COCOK','Pemilik tidak berhak mengubah izin.');
   if(!Array.isArray(izin)||izin.length===0||izin.some(v=>!IZIN.has(v))||new Set(izin).size!==izin.length)return tolak('IZIN_TIDAK_VALID','Izin baru tidak valid.');
   if(izin.includes('tulis')&&izin.includes('eksekusi'))return tolak('W_X_DILARANG','W+X dilarang.');
   x.izin=[...izin];catat('IZIN_DIUBAH','DIIZINKAN','Izin blok diperbarui.',{id:x.id,izin:[...izin]});return HASIL([],{blok:bentuk(x)});
  },
  inspeksi({pemilik,kelas,status='AKTIF'}={}){return [...aktif.values()].filter(x=>(pemilik===undefined||x.pemilik===kunciPemilik(pemilik))&&(kelas===undefined||x.kelas===kelas)&&x.status===status).map(bentuk);},
  cariKebocoran({pemilik}={}){const blok=this.inspeksi({pemilik});return HASIL([],{jumlahKebocoran:blok.length,halamanTerbuka:blok.reduce((n,x)=>n+x.jumlahHalaman,0),blok:blok.map(x=>({id:x.id,pemilik:x.pemilik,tag:x.tag,umurTidakTersedia:true}))});},
  verifikasi,
  ambilAudit({batas=Math.min(100,kapasitasAudit)}={}){if(!Number.isSafeInteger(batas)||batas<1||batas>kapasitasAudit)return HASIL(['Batas audit tidak valid.']);return HASIL([],{audit:salin(audit.slice(-batas))});},
  statistik(){return {jumlahBlokAktif:aktif.size,halamanAktif:[...aktif.values()].reduce((n,x)=>n+x.jumlahHalaman,0),alokasiBerhasil,pelepasanBerhasil,ditolak,doubleFree,useAfterFree,kegagalanAllocator,jumlahRiwayatDilepas:riwayat.size,jumlahAudit:audit.length};},
  batasImplementasi(){return ['Canary, status blok, penanda bebas, dan generasi adalah metadata perangkat lunak; belum ada red-zone fisik atau byte poisoning aktual.','Allocator dasar Fase 5 tidak menyimpan isi byte halaman; penanda bebas tidak menimpa RAM.','Belum ada interrupt guard page, ASan/KASAN, memory tagging hardware, atau proteksi MMU aktif.','Deteksi kebocoran hanya melaporkan alokasi aktif yang tercatat; tidak mengukur heap native proses Node.js.'];}
 };
}
