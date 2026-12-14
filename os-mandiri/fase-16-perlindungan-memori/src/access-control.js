const OPERASI=new Set(['baca','tulis','eksekusi']);
const MODE=new Set(['pengguna','kernel']);
const HASIL=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const aman=x=>Number.isSafeInteger(x)&&x>=0;
export function buatPengendaliAksesMemori({pengelolaProses,pageFault,kapasitasAudit=1000}={}){
 if(!pengelolaProses||typeof pengelolaProses.ambil!=='function')throw new TypeError('Pengelola proses Fase 12 wajib tersedia.');
 if(!pageFault||typeof pageFault.akses!=='function'||typeof pageFault.daftar!=='function')throw new TypeError('Pengelola page fault Fase 15 wajib tersedia.');
 if(!Number.isSafeInteger(kapasitasAudit)||kapasitasAudit<1||kapasitasAudit>100000)throw new RangeError('Kapasitas audit harus 1–100000.');
 const audit=[];let diizinkan=0,ditolak=0,nomor=1;
 function catat({permintaan,keputusan,kode,detail}){
  audit.push({id:nomor++,waktu:new Date().toISOString(),pemintaPid:permintaan.pemintaPid,targetPid:permintaan.targetPid,alamat:permintaan.alamat,operasi:permintaan.operasi,mode:permintaan.mode,keputusan,kode,detail});
  if(audit.length>kapasitasAudit)audit.shift();
 }
 function tolak(permintaan,kode,pesan){
  ditolak++;catat({permintaan,keputusan:'DITOLAK',kode,detail:pesan});
  return HASIL([pesan],{diizinkan:false,kode,pemintaPid:permintaan.pemintaPid,targetPid:permintaan.targetPid});
 }
 function cekAkses(input={}){
  const p={pemintaPid:input.pemintaPid,targetPid:input.targetPid??input.pemintaPid,alamat:input.alamat,operasi:input.operasi??'baca',mode:input.mode??'pengguna'};
  if(!Number.isSafeInteger(p.pemintaPid)||p.pemintaPid<1||!Number.isSafeInteger(p.targetPid)||p.targetPid<1||!aman(p.alamat)||!OPERASI.has(p.operasi)||!MODE.has(p.mode))
   return tolak(p,'PERMINTAAN_TIDAK_VALID','PID, alamat, operasi, atau mode akses tidak valid.');
  const peminta=pengelolaProses.ambil(p.pemintaPid),target=pengelolaProses.ambil(p.targetPid);
  if(!peminta.valid||peminta.proses.status!=='aktif')return tolak(p,'PEMINTA_TIDAK_AKTIF','Proses peminta tidak ditemukan atau tidak aktif.');
  if(!target.valid||target.proses.status!=='aktif')return tolak(p,'TARGET_TIDAK_AKTIF','Proses target tidak ditemukan atau tidak aktif.');
  if(p.pemintaPid!==p.targetPid)return tolak(p,'ISOLASI_ANTARPROSES','Akses lintas proses ditolak; belum ada mekanisme memori bersama yang terotorisasi.');
  const wilayah=pageFault.daftar(p.targetPid).find(w=>p.alamat>=w.alamatVirtual&&p.alamat<w.alamatVirtual+w.ukuran);
  if(!wilayah)return tolak(p,'WILAYAH_TIDAK_TERDAFTAR','Alamat tidak berada dalam wilayah memori yang didaftarkan.');
  if(wilayah.ruang==='kernel'&&p.mode!=='kernel')return tolak(p,'PROTEKSI_KERNEL','Mode pengguna tidak dapat mengakses wilayah memori kernel.');
  if(!wilayah.izin.includes(p.operasi))return tolak(p,'IZIN_OPERASI_DITOLAK','Wilayah tidak memberikan izin untuk operasi yang diminta.');
  const akses=pageFault.akses({pid:p.targetPid,alamat:p.alamat,operasi:p.operasi,mode:p.mode});
  if(!akses.valid)return tolak(p,akses.fault?.jenisFault??'AKSES_MEMORI_GAGAL',akses.errors.join(' '));
  diizinkan++;catat({permintaan:p,keputusan:'DIIZINKAN',kode:'AKSES_VALID',detail:'Pemeriksaan kebijakan dan pemetaan memori berhasil.'});
  return HASIL([],{diizinkan:true,pemintaPid:p.pemintaPid,targetPid:p.targetPid,alamat:p.alamat,operasi:p.operasi,mode:p.mode,akses});
 }
 function verifikasi(){
  const e=[];let idSebelumnya=0;
  for(const x of audit){if(!Number.isSafeInteger(x.id)||x.id<=idSebelumnya)e.push('Urutan ID audit tidak konsisten.');idSebelumnya=x.id;if(!['DIIZINKAN','DITOLAK'].includes(x.keputusan))e.push('Keputusan audit tidak dikenal.');if(!OPERASI.has(x.operasi))e.push('Operasi audit tidak sah.');}
  if(audit.length>kapasitasAudit)e.push('Audit melebihi kapasitas.');
  return HASIL(e,{jumlahAudit:audit.length,kapasitasAudit});
 }
 return {
  cekAkses,
  ambilAudit({batas=Math.min(100,kapasitasAudit),keputusan=null}={}){if(!Number.isSafeInteger(batas)||batas<1||batas>kapasitasAudit)return HASIL(['Batas audit tidak valid.']);if(keputusan!==null&&!['DIIZINKAN','DITOLAK'].includes(keputusan))return HASIL(['Filter keputusan tidak valid.']);const data=audit.filter(x=>keputusan===null||x.keputusan===keputusan).slice(-batas).map(x=>({...x}));return HASIL([],{audit:data});},
  statistik(){return {jumlahDiizinkan:diizinkan,jumlahDitolak:ditolak,jumlahAudit:audit.length,kapasitasAudit};},
  verifikasi,
  batasImplementasi(){return ['Pengendalian akses dan audit adalah kebijakan perangkat lunak di atas model Fase 12–15, bukan proteksi CPU aktif.','Akses lintas proses selalu ditolak; shared memory dan capability lintas proses belum tersedia.','Audit berada di memori proses pengendali dan belum persisten atau tahan manipulasi kernel.','Belum ada privilege ring, syscall boundary, MMU aktif, SMEP/SMAP, PAN, atau proteksi DMA perangkat keras.'];}
 };
}
