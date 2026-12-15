const KATEGORI=new Set(['CHAR','BLOCK','TIMER','DISPLAY','INPUT','NETWORK','USB','STORAGE','AUDIO','GPU','POWER']);
const STATUS=new Set(['UNINITIALIZED','INITIALIZED','RUNNING','SUSPENDED','FAILED']);
const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const objek=v=>v!==null&&typeof v==='object'&&!Array.isArray(v);
const salin=v=>structuredClone(v);
const NAMA=/^[a-z][a-z0-9.-]{1,63}$/;
function validasiDriver(d){
 const e=[];
 if(!objek(d))return hasil(['Definisi driver harus berupa objek.']);
 if(typeof d.nama!=='string'||!NAMA.test(d.nama))e.push('Nama driver harus unik dan mengikuti format huruf kecil.');
 if(!KATEGORI.has(d.kategori))e.push('Kategori perangkat tidak didukung.');
 if(typeof d.versi!=='string'||!/^\d+\.\d+\.\d+$/.test(d.versi))e.push('Versi driver harus memakai format semver sederhana.');
 if(d.dependensi!==undefined&&(!Array.isArray(d.dependensi)||d.dependensi.some(x=>typeof x!=='string'||!NAMA.test(x))))e.push('Dependensi harus berupa daftar nama driver yang valid.');
 if(d.prioritas!==undefined&&(!Number.isInteger(d.prioritas)||d.prioritas<0||d.prioritas>1000))e.push('Prioritas harus berupa bilangan 0–1000.');
 if(!objek(d.driver))e.push('Implementasi driver wajib disediakan.');
 else for(const m of ['inisialisasi','operasi','matikan'])if(typeof d.driver[m]!=='function')e.push('Driver wajib menyediakan fungsi '+m+'.');
 if(d.driver&&d.driver.gantung!==undefined&&typeof d.driver.gantung!=='function')e.push('Fungsi gantung harus berupa fungsi.');
 if(d.driver&&d.driver.bangun!==undefined&&typeof d.driver.bangun!=='function')e.push('Fungsi bangun harus berupa fungsi.');
 if(d.driver&&d.driver.interupsi!==undefined&&typeof d.driver.interupsi!=='function')e.push('Fungsi interupsi harus berupa fungsi.');
 return hasil(e);
}
export function buatDriverRegistry({pencatat=null}={}){
 const drivers=new Map(),perangkat=new Map(),audit=[];let urutan=0;
 function catat(kode,data={}){const entri={urutan:++urutan,waktu:new Date().toISOString(),kode,...data};audit.push(entri);if(audit.length>2000)audit.shift();if(pencatat&&typeof pencatat.catat==='function')pencatat.catat({tingkat:'INFO',komponen:'perangkat',kodeEvent:kode,pesan:JSON.stringify(data)});}
 function cari(nama){return drivers.get(nama);}
 function daftarDriver(){return [...drivers.values()].map(d=>({nama:d.nama,kategori:d.kategori,versi:d.versi,status:d.status,dependensi:[...d.dependensi],perangkat:[...d.perangkat]}));}
 function urutanInisialisasi(){
  const hasilUrut=[],kunjungan=new Set(),aktif=new Set();
  function kunjungi(nama){if(aktif.has(nama))throw new Error('Siklus dependensi terdeteksi pada '+nama+'.');if(kunjungan.has(nama))return;const d=cari(nama);if(!d)throw new Error('Dependensi driver tidak ditemukan: '+nama+'.');aktif.add(nama);for(const dep of d.dependensi){if(!cari(dep))throw new Error('Dependensi driver tidak ditemukan: '+dep+'.');kunjungi(dep);}aktif.delete(nama);kunjungan.add(nama);hasilUrut.push(d);}
  [...drivers.values()].sort((a,b)=>a.prioritas-b.prioritas||a.nama.localeCompare(b.nama)).forEach(d=>kunjungi(d.nama));
  return hasilUrut;
 }
 async function panggil(d,metode,...args){try{return await d.driver[metode](...args);}catch(err){return hasil([metode+' driver '+d.nama+' gagal: '+(err?.message??String(err))]);}}
 function gagal(d,errors){d.status='FAILED';d.kesalahan=errors;catat('DRIVER_FAILED',{nama:d.nama,errors});return hasil(errors,{status:d.status,nama:d.nama});}
 return {
  daftarkanDriver(definisi){
   const v=validasiDriver(definisi);if(!v.valid)return v;
   if(drivers.has(definisi.nama))return hasil(['Driver dengan nama '+definisi.nama+' sudah terdaftar.']);
   if(definisi.dependensi?.includes(definisi.nama))return hasil(['Driver tidak boleh bergantung pada dirinya sendiri.']);
   const d={nama:definisi.nama,kategori:definisi.kategori,versi:definisi.versi,dependensi:[...(definisi.dependensi??[])],prioritas:definisi.prioritas??100,driver:definisi.driver,status:'UNINITIALIZED',perangkat:new Set(),kesalahan:[]};
   drivers.set(d.nama,d);catat('DRIVER_REGISTERED',{nama:d.nama,kategori:d.kategori,versi:d.versi});
   return hasil([],{nama:d.nama,status:d.status});
  },
  hapusDriver(nama){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);
   if(d.status==='RUNNING'||d.status==='SUSPENDED'||d.status==='INITIALIZED')return hasil(['Driver harus dimatikan sebelum dihapus.']);
   if([...drivers.values()].some(x=>x.dependensi.includes(nama)))return hasil(['Driver masih menjadi dependensi driver lain.']);
   if(d.perangkat.size)return hasil(['Driver masih terpasang pada perangkat.']);
   drivers.delete(nama);catat('DRIVER_REMOVED',{nama});return hasil([],{dihapus:nama});
  },
  daftarkanPerangkat(p){
   if(!objek(p)||typeof p.id!=='string'||!NAMA.test(p.id))return hasil(['Identitas perangkat tidak valid.']);
   if(perangkat.has(p.id))return hasil(['Perangkat '+p.id+' sudah terdaftar.']);
   if(!KATEGORI.has(p.kategori))return hasil(['Kategori perangkat tidak didukung.']);
   if(p.vendorId!==undefined&&(!Number.isInteger(p.vendorId)||p.vendorId<0||p.vendorId>0xffff))return hasil(['Vendor ID harus 0–65535.']);
   if(p.deviceId!==undefined&&(!Number.isInteger(p.deviceId)||p.deviceId<0||p.deviceId>0xffff))return hasil(['Device ID harus 0–65535.']);
   if(p.irq!==undefined&&(!Number.isInteger(p.irq)||p.irq<0||p.irq>255))return hasil(['IRQ harus 0–255.']);
   const rec={id:p.id,kategori:p.kategori,vendorId:p.vendorId??null,deviceId:p.deviceId??null,alamat:p.alamat??null,irq:p.irq??null,metadata:objek(p.metadata)?salin(p.metadata):{} ,driver:null,status:'TERDAFTAR'};
   perangkat.set(rec.id,rec);catat('DEVICE_REGISTERED',{id:rec.id,kategori:rec.kategori});return hasil([],{perangkat:salin(rec)});
  },
  pasangkanDriver(id,nama){
   const p=perangkat.get(id),d=cari(nama);if(!p)return hasil(['Perangkat tidak ditemukan.']);if(!d)return hasil(['Driver tidak ditemukan.']);
   if(p.kategori!==d.kategori)return hasil(['Kategori driver tidak cocok dengan perangkat.']);
   if(p.driver)return hasil(['Perangkat sudah memiliki driver.']);
   p.driver=nama;d.perangkat.add(id);p.status='DRIVER_TERPASANG';catat('DRIVER_ATTACHED',{id,nama});return hasil([],{id,nama});
  },
  lepaskanDriver(id){
   const p=perangkat.get(id);if(!p)return hasil(['Perangkat tidak ditemukan.']);if(!p.driver)return hasil(['Perangkat belum memiliki driver.']);
   const d=cari(p.driver);if(d&&(d.status==='RUNNING'||d.status==='SUSPENDED'||d.status==='INITIALIZED'))return hasil(['Driver harus dimatikan sebelum dilepas.']);
   const nama=p.driver;d?.perangkat.delete(id);p.driver=null;p.status='TERDAFTAR';catat('DRIVER_DETACHED',{id,nama});return hasil([],{id,nama});
  },
  async inisialisasi(nama,konfigurasi={}){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='UNINITIALIZED')return hasil(['Driver hanya dapat diinisialisasi dari status UNINITIALIZED.']);
   for(const dep of d.dependensi)if(cari(dep)?.status!=='INITIALIZED'&&cari(dep)?.status!=='RUNNING')return hasil(['Dependensi '+dep+' belum diinisialisasi.']);
   const r=await panggil(d,'inisialisasi',{konfigurasi:salin(konfigurasi),perangkat:[...d.perangkat].map(id=>salin(perangkat.get(id)))});
   if(!r.valid)return gagal(d,r.errors);d.status='INITIALIZED';catat('DRIVER_INITIALIZED',{nama});return hasil([],{nama,status:d.status,hasil:r});
  },
  async jalankan(nama){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='INITIALIZED')return hasil(['Driver harus berstatus INITIALIZED sebelum dijalankan.']);
   for(const dep of d.dependensi)if(!['INITIALIZED','RUNNING'].includes(cari(dep)?.status))return hasil(['Dependensi '+dep+' tidak siap.']);
   d.status='RUNNING';catat('DRIVER_RUNNING',{nama});return hasil([],{nama,status:d.status});
  },
  async inisialisasiSemua(){
   let urut;try{urut=urutanInisialisasi();}catch(e){return hasil([e.message]);}
   const siap=[];
   for(const d of urut){if(d.status==='RUNNING'||d.status==='INITIALIZED')continue;if(d.status!=='UNINITIALIZED')return hasil(['Driver '+d.nama+' tidak dapat diinisialisasi dari status '+d.status+'.'],{siap});const r=await this.inisialisasi(d.nama);if(!r.valid)return hasil(r.errors,{siap,gagal:d.nama});siap.push(d.nama);}
   return hasil([],{urutan:urut.map(d=>d.nama),siap});
  },
  async jalankanSemua(){
   let urut;try{urut=urutanInisialisasi();}catch(e){return hasil([e.message]);}
   const berjalan=[];for(const d of urut){if(d.status==='RUNNING')continue;if(d.status!=='INITIALIZED')return hasil(['Driver '+d.nama+' belum diinisialisasi.'],{berjalan});const r=await this.jalankan(d.nama);if(!r.valid)return hasil(r.errors,{berjalan,gagal:d.nama});berjalan.push(d.nama);}
   return hasil([],{berjalan});
  },
  async operasi(nama,permintaan){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='RUNNING')return hasil(['Operasi hanya diizinkan pada driver RUNNING.']);if(!objek(permintaan)||typeof permintaan.jenis!=='string'||!NAMA.test(permintaan.jenis))return hasil(['Jenis operasi tidak valid.']);
   const r=await panggil(d,'operasi',salin(permintaan));if(!r.valid)return gagal(d,r.errors);catat('DEVICE_OPERATION',{nama,jenis:permintaan.jenis});return hasil([],{nama,hasil:r});
  },
  async tanganiInterupsi(nama,data={}){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='RUNNING')return hasil(['Interupsi hanya boleh diteruskan ke driver RUNNING.']);if(typeof d.driver.interupsi!=='function')return hasil(['Driver tidak menyediakan handler interupsi.']);
   const r=await panggil(d,'interupsi',salin(data));if(!r.valid)return gagal(d,r.errors);catat('DEVICE_INTERRUPT',{nama});return hasil([],{nama,hasil:r});
  },
  async gantung(nama){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='RUNNING')return hasil(['Hanya driver RUNNING yang dapat digantung.']);if(typeof d.driver.gantung!=='function')return hasil(['Driver tidak mendukung penangguhan.']);
   const r=await panggil(d,'gantung');if(!r.valid)return gagal(d,r.errors);d.status='SUSPENDED';catat('DRIVER_SUSPENDED',{nama});return hasil([],{nama,status:d.status});
  },
  async bangun(nama){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(d.status!=='SUSPENDED')return hasil(['Hanya driver SUSPENDED yang dapat dibangunkan.']);if(typeof d.driver.bangun!=='function')return hasil(['Driver tidak mendukung pemulihan.']);
   const r=await panggil(d,'bangun');if(!r.valid)return gagal(d,r.errors);d.status='RUNNING';catat('DRIVER_RESUMED',{nama});return hasil([],{nama,status:d.status});
  },
  async matikan(nama){
   const d=cari(nama);if(!d)return hasil(['Driver tidak ditemukan.']);if(!['RUNNING','SUSPENDED','INITIALIZED'].includes(d.status))return hasil(['Driver tidak berada pada status yang dapat dimatikan.']);
   const pemakai=[...drivers.values()].filter(x=>x.dependensi.includes(nama)&&['RUNNING','SUSPENDED'].includes(x.status));if(pemakai.length)return hasil(['Matikan dahulu driver yang bergantung pada '+nama+': '+pemakai.map(x=>x.nama).join(', ')+'.']);
   const r=await panggil(d,'matikan');if(!r.valid)return gagal(d,r.errors);d.status='UNINITIALIZED';catat('DRIVER_STOPPED',{nama});return hasil([],{nama,status:d.status});
  },
  async matikanSemua(){
   let urut;try{urut=urutanInisialisasi().reverse();}catch(e){return hasil([e.message]);}
   const mati=[];for(const d of urut){if(!['RUNNING','SUSPENDED','INITIALIZED'].includes(d.status))continue;const r=await this.matikan(d.nama);if(!r.valid)return hasil(r.errors,{dimatikan:mati,gagal:d.nama});mati.push(d.nama);}
   return hasil([],{dimatikan:mati});
  },
  status(nama){const d=cari(nama);return d?hasil([],{driver:{nama:d.nama,kategori:d.kategori,versi:d.versi,status:d.status,dependensi:[...d.dependensi],perangkat:[...d.perangkat],kesalahan:[...d.kesalahan]}}):hasil(['Driver tidak ditemukan.']);},
  statusPerangkat(id){const p=perangkat.get(id);return p?hasil([],{perangkat:salin(p)}):hasil(['Perangkat tidak ditemukan.']);},
  daftarDriver,daftarPerangkat(){return [...perangkat.values()].map(salin);},
  verifikasi(){
   const e=[];for(const d of drivers.values()){for(const dep of d.dependensi)if(!drivers.has(dep))e.push('Dependensi '+dep+' pada '+d.nama+' tidak terdaftar.');for(const id of d.perangkat){const p=perangkat.get(id);if(!p||p.driver!==d.nama)e.push('Relasi perangkat-driver tidak konsisten: '+d.nama+'/'+id+'.');}if(!STATUS.has(d.status))e.push('Status driver tidak sah: '+d.nama+'.');}
   for(const p of perangkat.values())if(p.driver){const d=cari(p.driver);if(!d||!d.perangkat.has(p.id))e.push('Relasi driver-perangkat tidak konsisten: '+p.id+'.');}
   try{urutanInisialisasi();}catch(err){e.push(err.message);}
   return hasil(e,{jumlahDriver:drivers.size,jumlahPerangkat:perangkat.size});
  },
  statistik(){const status={};for(const s of STATUS)status[s]=[...drivers.values()].filter(d=>d.status===s).length;return {jumlahDriver:drivers.size,jumlahPerangkat:perangkat.size,status};},
  ambilAudit({batas=100}={}){if(!Number.isInteger(batas)||batas<1||batas>2000)return hasil(['Batas audit harus 1–2000.']);return hasil([],{audit:salin(audit.slice(-batas))});},
  daftarStatus(){return [...STATUS];}
 };
}
