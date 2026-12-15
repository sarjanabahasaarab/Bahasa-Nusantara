const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const isObj=x=>x!==null&&typeof x==='object'&&!Array.isArray(x);
const int=(x,min,max)=>Number.isSafeInteger(x)&&x>=min&&x<=max;
function aman(value,seen=new WeakSet(),depth=0){
 if(value===null||value===undefined||typeof value==='string'||typeof value==='boolean')return value??null;
 if(typeof value==='bigint')return '0x'+value.toString(16);
 if(typeof value==='number')return Number.isFinite(value)?value:String(value);
 if(typeof value==='function')return '[fungsi]';
 if(depth>8)return '[batas-kedalaman]';
 if(typeof value==='object'){
  if(seen.has(value))return '[referensi-siklus]';
  seen.add(value);
  if(Array.isArray(value))return value.slice(0,128).map(v=>aman(v,seen,depth+1));
  const out={};
  for(const [k,v] of Object.entries(value).slice(0,128)){
   if(/password|token|secret|credential|private.?key/i.test(k))out[k]='[disamarkan]';
   else out[k]=aman(v,seen,depth+1);
  }
  return out;
 }
 return String(value);
}
function serial(value){return JSON.stringify(aman(value));}
function checksum(text){
 // FNV-1a 64-bit untuk deteksi perubahan tidak disengaja; bukan hash kriptografis.
 let h=0xcbf29ce484222325n;
 for(let i=0;i<text.length;i++){h^=BigInt(text.charCodeAt(i));h=BigInt.asUintN(64,h*0x100000001b3n);}
 return h.toString(16).padStart(16,'0');
}
function checksumReport(report){const {integritas,penyimpanan,pemulihan,...stable}=report;return checksum(serial(stable));}
function formatHex(v){
 if(v===null||v===undefined)return 'tidak tersedia';
 try{return '0x'+BigInt(v).toString(16);}catch{return String(v);}
}
function layarPanic(report){
 const lines=[
 '============================================================',
 '                 NUSANTARA OS — KERNEL PANIC',
 '============================================================',
 'Sistem menghentikan operasi karena kesalahan kernel fatal.',
 '',
 'ID Laporan : '+report.id,
 'Waktu      : '+report.waktu,
 'Penyebab   : '+report.penyebab,
 'Exception  : '+(report.exception?.nama??'Tidak diketahui'),
 'Vector     : '+(report.exception?.vector??'—'),
 'Mode       : '+(report.exception?.mode??'—'),
 'RIP        : '+formatHex(report.register?.rip),
 'RSP        : '+formatHex(report.register?.rsp),
 'RFLAGS     : '+formatHex(report.register?.rflags),
 'Error Code : '+formatHex(report.exception?.errorCode),
 'CR2        : '+formatHex(report.register?.cr2),
 '',
 'Diagnostik:',
 ...report.diagnostik.map(x=>' - '+x),
 '',
 'Laporan crash: '+(report.penyimpanan?.status??'BELUM DISIMPAN'),
 'Pemulihan    : '+report.pemulihan.status,
 '============================================================',
 'Jangan lanjutkan operasi kernel sebelum sistem diperiksa.'
 ];
 return lines.join('\n');
}
export function buatPengelolaPanicKernel({
 simpanLaporan=null,mintaRestart=null,tampilkanLayar=null,
 kapasitasLaporan=32,izinkanRestartKernel=false,versiOS='dev',
 jam=()=>new Date().toISOString()
}={}){
 for(const [k,v] of Object.entries({simpanLaporan,mintaRestart,tampilkanLayar}))
  if(v!==null&&typeof v!=='function')throw new TypeError(k+' harus fungsi atau null.');
 if(!int(kapasitasLaporan,1,1000))throw new RangeError('Kapasitas laporan harus 1–1000.');
 if(typeof izinkanRestartKernel!=='boolean')throw new TypeError('izinkanRestartKernel harus boolean.');
 if(typeof jam!=='function')throw new TypeError('jam harus fungsi.');
 const laporan=[],audit=[];
 let sequence=0,panicAktif=false,panicTerakhir=null,layarTerakhir='';
 const statistik={dibuat:0,tersimpan:0,gagalSimpan:0,restartDiminta:0,restartDitolak:0};
 function catat(record){audit.push({...record});if(audit.length>kapasitasLaporan*4)audit.shift();}
 function buatLaporan(event={}){
  if(!isObj(event))return hasil(['Event crash harus objek.']);
  const exception=isObj(event.exception)?event.exception:{};
  const frame=isObj(exception.frame)?exception.frame:(isObj(event.frame)?event.frame:{});
  const registers=isObj(frame.registers)?frame.registers:{};
  const isKernel=event.mode==='KERNEL'||exception.mode==='KERNEL'||frame.isUserMode===false||
   (frame.cs!==undefined&&(Number(frame.cs)&3)===0);
  const jenis=isKernel?'KERNEL_PANIC':'CRASH_PROSES';
  const id='NUS-CRASH-'+String(++sequence).padStart(6,'0');
  const diagnostics=Array.isArray(event.diagnostik)?event.diagnostik:
   (Array.isArray(exception.diagnostik)?exception.diagnostik:[]);
  const report={
   skema:'nusantara.crash.v1',id,versiOS:String(versiOS),waktu:String(jam()),
   jenis,penyebab:String(event.penyebab??exception.nama??'Penyebab tidak diketahui').slice(0,512),
   exception:{vector:int(exception.vector,0,255)?exception.vector:null,nama:String(exception.nama??'Tidak diketahui').slice(0,128),
    mode:isKernel?'KERNEL':'PENGGUNA',errorCode:aman(exception.errorCode??frame.errorCode??null)},
   register:{rip:aman(registers.rip??frame.rip??null),rsp:aman(registers.rsp??frame.rsp??null),
    rflags:aman(registers.rflags??frame.rflags??null),cr2:aman(frame.cr2FaultAddress??event.cr2??null),
    umum:aman(registers)},
   konteks:aman(event.konteks??exception.frame?.metadata??{}),
   diagnostik:diagnostics.slice(-64).map(x=>String(typeof x==='string'?x:serial(x)).slice(0,1024)),
   penyimpanan:{status:'MENUNGGU',lokasi:null},
   pemulihan:{status:isKernel?'DIBLOKIR_SECARA_DEFAULT':'TIDAK_DIPERLUKAN',alasan:isKernel?'Kernel panic tidak boleh dilanjutkan otomatis.':'Crash proses harus ditangani process manager.'}
  };
  report.integritas={algoritma:'FNV-1a-64-nonkriptografis',nilai:checksumReport(report)};
  return hasil([],{report});
 }
 async function tangani(event={}){
  if(panicAktif&&event?.mode==='KERNEL')return hasil(['Kernel panic sudah aktif; crash kernel berikutnya hanya dicatat sebagai kejadian lanjutan.'],{status:'PANIC_SUDAH_AKTIF',laporan:panicTerakhir?.id});
  const built=buatLaporan(event);if(!built.valid)return built;
  const report=built.report;statistik.dibuat++;
  if(report.jenis==='KERNEL_PANIC'){panicAktif=true;panicTerakhir=report;}
  laporan.push(report);if(laporan.length>kapasitasLaporan)laporan.shift();
  catat({aksi:'CRASH_REPORT_CREATED',id:report.id,jenis:report.jenis});
  let persist={valid:false,errors:['Backend penyimpanan belum dipasang.']};
  if(simpanLaporan){
   try{
    const response=await simpanLaporan({id:report.id,laporan:serial(report),report:aman(report)});
    if(response===false||response?.valid===false)persist={valid:false,errors:response?.errors??['Penyimpanan menolak laporan.']};
    else persist={valid:true,lokasi:response?.lokasi??null};
   }catch(e){persist={valid:false,errors:[e?.message??String(e)]};}
  }
  report.penyimpanan={status:persist.valid?'TERSIMPAN':(simpanLaporan?'GAGAL':'BACKEND_TIDAK_ADA'),lokasi:persist.lokasi??null};
  if(persist.valid)statistik.tersimpan++;else statistik.gagalSimpan++;
  const screen=layarPanic(report);layarTerakhir=screen;
  let display={valid:true,diabaikan:true};
  if(tampilkanLayar){
   try{const v=await tampilkanLayar({teks:screen,report:aman(report)});if(v===false||v?.valid===false)display={valid:false,errors:v?.errors??['Backend layar menolak tampilan.']};}
   catch(e){display={valid:false,errors:[e?.message??String(e)]};}
  }
  catat({aksi:'CRASH_SCREEN_RENDERED',id:report.id,valid:display.valid});
  return hasil([],{status:report.jenis,report:aman(report),layar:screen,penyimpanan:persist,tampilan:display});
 }
 async function mintaPemulihan({id,aksi='RESTART_KERNEL',alasan='Permintaan operator'}={}){
  const report=laporan.find(x=>x.id===id);
  if(!report)return hasil(['ID laporan tidak ditemukan.']);
  if(aksi!=='RESTART_KERNEL')return hasil(['Aksi pemulihan tidak dikenal.']);
  if(report.jenis!=='KERNEL_PANIC'||!izinkanRestartKernel||!mintaRestart){
   statistik.restartDitolak++;catat({aksi:'RESTART_DITOLAK',id,alasan:'Kebijakan atau backend tidak mengizinkan.'});
   return hasil(['Restart kernel ditolak: perlu izin eksplisit dan backend restart platform.'],{status:'DITOLAK'});
  }
  try{
   const r=await mintaRestart({id,alasan:String(alasan).slice(0,512),report:aman(report)});
   if(r===false||r?.valid===false){statistik.restartDitolak++;return hasil(r?.errors??['Backend restart menolak permintaan.'],{status:'DITOLAK'});}
   statistik.restartDiminta++;report.pemulihan={status:'RESTART_DIMINTA',alasan:String(alasan).slice(0,512)};
   catat({aksi:'RESTART_DIMINTA',id});
   return hasil([],{status:'RESTART_DIMINTA',id});
  }catch(e){statistik.restartDitolak++;return hasil([e?.message??String(e)],{status:'GAGAL'});}
 }
 function ambilLaporan(id=null){const values=id===null?laporan:laporan.filter(x=>x.id===id);return values.map(x=>aman(x));}
 function ekspor(id){
  const report=laporan.find(x=>x.id===id);
  if(!report)return hasil(['ID laporan tidak ditemukan.']);
  const body=serial(report);
  return hasil([],{namaBerkas:id+'.json',mime:'application/json',konten:body,integritas:report.integritas});
 }
 function verifikasi(){
  const errors=[];
  if(laporan.length>kapasitasLaporan)errors.push('Jumlah laporan melebihi kapasitas.');
  if(panicAktif&&!panicTerakhir)errors.push('Status panic tidak memiliki laporan terakhir.');
  for(const r of laporan){
   const expected=checksumReport(r);
   if(expected!==r.integritas?.nilai)errors.push('Integritas laporan '+r.id+' tidak cocok.');
  }
  return hasil(errors,{jumlahLaporan:laporan.length,panicAktif});
 }
 return {
  tangani,mintaPemulihan,ambilLaporan,ekspor,verifikasi,
  status:()=>({panicAktif,laporan:laporan.length,laporanTerakhir:panicTerakhir?.id??null,statistik:{...statistik}}),
  layarTerakhir:()=>layarTerakhir,
  resetSimulasi:()=>{panicAktif=false;panicTerakhir=null;layarTerakhir='';catat({aksi:'RESET_SIMULASI'});return hasil([],{status:'RESET_SIMULASI'});},
  batasImplementasi:()=>[
   'Layar panic berupa teks yang dikirim ke callback; belum ada framebuffer, GPU console, atau tampilan layar native.',
   'Penyimpanan crash bergantung pada callback; belum ada filesystem journaling, partisi dump, atau crash persistence saat listrik mati.',
   'Restart hanya permintaan callback; tidak mengeksekusi reboot perangkat. Kernel panic tidak otomatis dipulihkan.',
   'FNV-1a-64 hanya checksum deteksi perubahan, bukan autentikasi atau hash kriptografis.',
   'Stack trace dan register hanya berasal dari snapshot sintetis yang diberikan pemanggil; belum ada unwinder atau capture CPU native.'
  ]
 };
}
