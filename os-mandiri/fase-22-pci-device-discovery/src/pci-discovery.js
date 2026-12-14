const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const KATEGORI=new Map([
 ['01:00','STORAGE'],['01:01','STORAGE'],['01:06','STORAGE'],
 ['02:00','NETWORK'],['02:80','NETWORK'],
 ['03:00','DISPLAY'],['03:01','DISPLAY'],['03:02','DISPLAY'],
 ['04:00','AUDIO'],['04:01','AUDIO'],['04:03','AUDIO'],
 ['0c:03','USB'],['0c:05','INPUT']
]);
const namaHex=n=>n.toString(16).padStart(2,'0');
function validasiLokasi({bus,perangkat,fungsi}){
 return Number.isInteger(bus)&&bus>=0&&bus<=255&&Number.isInteger(perangkat)&&perangkat>=0&&perangkat<=31&&Number.isInteger(fungsi)&&fungsi>=0&&fungsi<=7;
}
function baca(reader,bus,perangkat,fungsi,offset){
 const v=reader(bus,perangkat,fungsi,offset);
 if(!Number.isInteger(v)||v<0||v>0xffffffff)throw new Error('Pembaca konfigurasi harus mengembalikan bilangan 32-bit unsigned.');
 return v>>>0;
}
function uraikanBar(reader,bus,perangkat,fungsi,headerType){
 const jumlah=headerType===0?6:headerType===1?2:0,daftar=[];
 for(let i=0;i<jumlah;i++){
  const offset=0x10+i*4,raw=baca(reader,bus,perangkat,fungsi,offset);
  if(raw===0||raw===0xffffffff){daftar.push({indeks:i,jenis:'TIDAK_DIPETAKAN',nilaiMentah:raw,alamat:null});continue;}
  if(raw&1){daftar.push({indeks:i,jenis:'IO',alamat:raw&0xfffffffc,lebar:32,bitKontrol:raw&3});continue;}
  const tipe=(raw>>>1)&3,alamatBawah=raw&0xfffffff0,prefetchable:!!(raw&8);
  if(tipe===2){
   if(i+1>=jumlah){daftar.push({indeks:i,jenis:'MEMORI_64_TIDAK_LENGKAP',alamat:alamatBawah,prefetchable:!!(raw&8)});continue;}
   const tinggi=baca(reader,bus,perangkat,fungsi,offset+4);
   const alamat=(BigInt(tinggi)<<32n)|BigInt(alamatBawah);
   daftar.push({indeks:i,jenis:'MEMORI',lebar:64,alamat:'0x'+alamat.toString(16),prefetchable:!!(raw&8),barPasangan:i+1});
   i++;
  }else if(tipe===0||tipe===1){
   daftar.push({indeks:i,jenis:'MEMORI',lebar:32,alamat:alamatBawah,prefetchable:!!(raw&8),tipeRuang:tipe===1?'di bawah 1MiB':'32-bit'});
  }else daftar.push({indeks:i,jenis:'MEMORI_TIPE_TIDAK_DIDUKUNG',alamat:alamatBawah,tipe});
 }
 return daftar;
}
function uraikanPerangkat(reader,bus,perangkat,fungsi){
 const id=baca(reader,bus,perangkat,fungsi,0),vendorId=id&0xffff,deviceId=id>>>16;
 if(vendorId===0xffff)return null;
 const kelas=baca(reader,bus,perangkat,fungsi,8),header=baca(reader,bus,perangkat,fungsi,0x0c);
 const classCode=(kelas>>>24)&255,subclass=(kelas>>>16)&255,programmingInterface=(kelas>>>8)&255,revision=kelas&255;
 const headerType=(header>>>16)&0x7f,multifunction=!!((header>>>23)&1);
 const bar=uraikanBar(reader,bus,perangkat,fungsi,headerType);
 let subsystemVendorId=null,subsystemId=null;
 if(headerType===0){const s=baca(reader,bus,perangkat,fungsi,0x2c);subsystemVendorId=s&0xffff;subsystemId=s>>>16;}
 const key=namaHex(classCode)+':'+namaHex(subclass);
 return {
  id:'pci-'+namaHex(bus)+'-'+namaHex(perangkat)+'-'+fungsi,
  bus,perangkat,fungsi,bdf:namaHex(bus)+':'+namaHex(perangkat)+'.'+fungsi,
  vendorId,deviceId,classCode,subclass,programmingInterface,revision,headerType,multifunction,
  subsystemVendorId,subsystemId,kategoriDriver:KATEGORI.get(key)??null,
  bridge:classCode===0x06&&subclass===0x04,
  busSekunder:null,bar,
  sumber:'PCI_CONFIG_SNAPSHOT'
 };
}
export function buatPciDiscovery({bacaKonfigurasi32,driverRegistry=null}={}){
 if(typeof bacaKonfigurasi32!=='function')throw new TypeError('bacaKonfigurasi32 wajib berupa fungsi.');
 const perangkat=new Map(),audit=[];
 function catat(kode,data){audit.push({kode,...data});if(audit.length>2000)audit.shift();}
 function bacaAman(bus,dev,fn,offset){return baca(bacaKonfigurasi32,bus,dev,fn,offset);}
 function temukanSatu(bus,dev,fn){
  const dasar=bacaAman(bus,dev,fn,0);if((dasar&0xffff)===0xffff)return null;
  return uraikanPerangkat(bacaAman,bus,dev,fn);
 }
 function pindai({busAwal=0,busAkhir=255,daftarkanKeRegistry=false}={}){
  if(!Number.isInteger(busAwal)||!Number.isInteger(busAkhir)||busAwal<0||busAkhir>255||busAwal>busAkhir)return hasil(['Rentang bus harus 0–255 dan bus awal tidak boleh melebihi bus akhir.']);
  const ditemukan=[],gagal=[];
  try{
   for(let bus=busAwal;bus<=busAkhir;bus++)for(let dev=0;dev<32;dev++){
    const pertama=temukanSatu(bus,dev,0);if(!pertama)continue;
    const daftar=[pertama];
    if(pertama.multifunction)for(let fn=1;fn<8;fn++){const p=temukanSatu(bus,dev,fn);if(p)daftar.push(p);}
    for(const p of daftar){
     if(p.bridge){const nomor=bacaAman(bus,dev,p.fungsi,0x18);p.busSekunder=(nomor>>>8)&255;}
     if(!perangkat.has(p.id)){perangkat.set(p.id,p);catat('PCI_DEVICE_DISCOVERED',{id:p.id,bdf:p.bdf,vendorId:p.vendorId,deviceId:p.deviceId,kategoriDriver:p.kategoriDriver});}
     ditemukan.push(structuredClone(p));
     if(daftarkanKeRegistry&&driverRegistry&&p.kategoriDriver){
      const r=driverRegistry.daftarkanPerangkat({id:p.id,kategori:p.kategoriDriver,vendorId:p.vendorId,deviceId:p.deviceId,alamat:p.bar.filter(x=>x.alamat!==null).map(x=>({jenis:x.jenis,alamat:x.alamat,lebar:x.lebar??null})),metadata:{bus:p.bus,perangkat:p.perangkat,fungsi:p.fungsi,bdf:p.bdf,classCode:p.classCode,subclass:p.subclass,programmingInterface:p.programmingInterface,revision:p.revision,bar:p.bar,sumber:p.sumber}});
      if(!r.valid&& !r.errors.some(e=>e.includes('sudah terdaftar')))gagal.push({id:p.id,errors:r.errors});
     }
    }
   }
  }catch(e){return hasil(['Pembacaan konfigurasi PCI gagal: '+e.message],{ditemukan,gagal});}
  catat('PCI_SCAN_COMPLETED',{busAwal,busAkhir,jumlah:ditemukan.length,daftarkanKeRegistry});
  return hasil(gagal.flatMap(x=>x.errors),{ditemukan,jumlah:ditemukan.length,gagal,registryTerhubung:!!(daftarkanKeRegistry&&driverRegistry)});
 }
 return {
  pindai,
  bacaPerangkat(bus,perangkatId,fungsi=0){
   if(!validasiLokasi({bus,perangkat:perangkatId,fungsi}))return hasil(['Alamat BDF tidak valid.']);
   try{const p=temukanSatu(bus,perangkatId,fungsi);return p?hasil([],{perangkat:p}):hasil(['Perangkat PCI tidak ditemukan pada alamat tersebut.']);}
   catch(e){return hasil(['Pembacaan konfigurasi PCI gagal: '+e.message]);}
  },
  daftarPerangkat(){return [...perangkat.values()].map(p=>structuredClone(p));},
  cariByVendorDevice(vendorId,deviceId){if(!Number.isInteger(vendorId)||vendorId<0||vendorId>65535||!Number.isInteger(deviceId)||deviceId<0||deviceId>65535)return hasil(['Vendor ID dan Device ID harus 0–65535.']);return hasil([],{perangkat:[...perangkat.values()].filter(p=>p.vendorId===vendorId&&p.deviceId===deviceId).map(p=>structuredClone(p))});},
  statistik(){const kategori={};for(const p of perangkat.values()){const k=p.kategoriDriver??'TIDAK_DIKENAL';kategori[k]=(kategori[k]??0)+1;}return {jumlah:perangkat.size,kategori};},
  ambilAudit(){return structuredClone(audit);},
  uraikanBar(bus,dev,fn,headerType=0){if(!validasiLokasi({bus,perangkat:dev,fungsi:fn})||![0,1].includes(headerType))return hasil(['Parameter BDF atau header type tidak valid.']);try{return hasil([],{bar:uraikanBar(bacaAman,bus,dev,fn,headerType)});}catch(e){return hasil([e.message]);}}
 };
}
