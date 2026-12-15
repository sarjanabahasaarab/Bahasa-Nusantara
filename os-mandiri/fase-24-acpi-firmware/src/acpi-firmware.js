const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const MAX_TABEL=1024*1024;
const asBytes=v=>v instanceof Uint8Array?v:v instanceof ArrayBuffer?new Uint8Array(v):ArrayBuffer.isView(v)?new Uint8Array(v.buffer,v.byteOffset,v.byteLength):Array.isArray(v)?Uint8Array.from(v):null;
const ascii=(b,o,n)=>String.fromCharCode(...b.subarray(o,o+n));
const sum8=b=>b.reduce((s,v)=>(s+v)&255,0);
const u16=(v,o)=>v.getUint16(o,true),u32=(v,o)=>v.getUint32(o,true);
const u64=(v,o)=>(BigInt(v.getUint32(o+4,true))<<32n)|BigInt(v.getUint32(o,true));
const hex=n=>'0x'+n.toString(16);
function validasiBytes(input,min=1){const b=asBytes(input);if(!b||b.length<min)throw new TypeError('Data firmware harus berupa byte array dengan panjang memadai.');return b;}
export function validasiRsdp(input){
 let b;try{b=validasiBytes(input,20);}catch(e){return hasil([e.message]);}
 if(ascii(b,0,8)!=='RSD PTR ')return hasil(['Signature RSDP tidak cocok.']);
 if(sum8(b.subarray(0,20))!==0)return hasil(['Checksum RSDP versi 1 tidak valid.']);
 const revision=b[15];
 if(revision<2)return hasil([],{revision,panjang:20,rsdtAlamat:BigInt(new DataView(b.buffer,b.byteOffset,b.byteLength).getUint32(16,true)),xsdtAlamat:null});
 if(b.length<36)return hasil(['RSDP versi 2 membutuhkan minimal 36 byte.']);
 const v=new DataView(b.buffer,b.byteOffset,b.byteLength),length=u32(v,20);
 if(length<36||length>4096||length>b.length)return hasil(['Panjang RSDP extended tidak valid.']);
 if(sum8(b.subarray(0,length))!==0)return hasil(['Checksum RSDP extended tidak valid.']);
 return hasil([],{revision,panjang:length,rsdtAlamat:BigInt(u32(v,16)),xsdtAlamat:u64(v,24),oemId:ascii(b,9,6)});
}
export function validasiTabelSdt(input,signature=null){
 let b;try{b=validasiBytes(input,36);}catch(e){return hasil([e.message]);}
 const v=new DataView(b.buffer,b.byteOffset,b.byteLength),sig=ascii(b,0,4),length=u32(v,4);
 if(signature&&sig!==signature)return hasil(['Signature tabel tidak sesuai: '+sig]);
 if(length<36||length>MAX_TABEL||length>b.length)return hasil(['Panjang tabel ACPI tidak valid atau melebihi batas.']);
 if(sum8(b.subarray(0,length))!==0)return hasil(['Checksum tabel '+sig+' tidak valid.']);
 return hasil([],{signature:sig,panjang:length,revision:b[8],oemId:ascii(b,10,6),oemTableId:ascii(b,16,8),oemRevision:u32(v,24),creatorId:ascii(b,28,4),creatorRevision:u32(v,32),bytes:b.slice(0,length)});
}
async function bacaBytes(bacaMemori,alamat,panjang){
 const raw=await bacaMemori(alamat,panjang),b=asBytes(raw);
 if(!b||b.length!==panjang)throw new Error('Pembaca memori harus mengembalikan tepat '+panjang+' byte.');
 return b;
}
export async function temukanRsdp({bacaMemori,kandidatAlamat=[]}={}){
 if(typeof bacaMemori!=='function')return hasil(['bacaMemori wajib berupa fungsi.']);
 const diperiksa=[];
 for(const alamatInput of kandidatAlamat){
  let alamat;try{alamat=BigInt(alamatInput);}catch{diperiksa.push({alamat:String(alamatInput),alasan:'Alamat tidak valid'});continue;}
  if(alamat<0n||alamat%16n!==0n){diperiksa.push({alamat:hex(alamat),alasan:'Alamat harus non-negatif dan sejajar 16 byte'});continue;}
  try{
   const awal=await bacaBytes(bacaMemori,alamat,20);
   if(ascii(awal,0,8)!=='RSD PTR '){diperiksa.push({alamat:hex(alamat),alasan:'Signature tidak ditemukan'});continue;}
   const revision=awal[15],length=revision>=2?36:20;
   let data=awal;
   if(length===36){const ext=await bacaBytes(bacaMemori,alamat,36),v=new DataView(ext.buffer,ext.byteOffset,ext.byteLength),n=u32(v,20);if(n<36||n>4096)throw new Error('Panjang RSDP extended tidak masuk akal.');data=n===36?ext:await bacaBytes(bacaMemori,alamat,n);}
   const valid=validasiRsdp(data);if(valid.valid)return hasil([],{alamat,rsdp:valid});
   diperiksa.push({alamat:hex(alamat),alasan:valid.errors});
  }catch(e){diperiksa.push({alamat:hex(alamat),alasan:e.message});}
 }
 return hasil(['RSDP tidak ditemukan pada daftar alamat kandidat.'],{diperiksa});
}
export async function bacaTabelSdt({alamat,bacaMemori,signature=null}={}){
 if(typeof bacaMemori!=='function')return hasil(['bacaMemori wajib berupa fungsi.']);
 let a;try{a=BigInt(alamat);if(a<=0n)throw new Error();}catch{return hasil(['Alamat fisik tabel ACPI tidak valid.']);}
 try{
  const header=await bacaBytes(bacaMemori,a,36),length=new DataView(header.buffer,header.byteOffset,header.byteLength).getUint32(4,true);
  if(length<36||length>MAX_TABEL)return hasil(['Panjang SDT di luar batas aman.']);
  const data=length===36?header:await bacaBytes(bacaMemori,a,length);
  const valid=validasiTabelSdt(data,signature);
  return valid.valid?hasil([],{alamat:a,tabel:valid}):valid;
 }catch(e){return hasil(['Gagal membaca SDT: '+e.message]);}
}
export function uraikanMcfg(input){
 const s=validasiTabelSdt(input,'MCFG');if(!s.valid)return s;
 const b=s.bytes,v=new DataView(b.buffer,b.byteOffset,b.byteLength);
 if(b.length<44||(b.length-44)%16!==0)return hasil(['Panjang payload MCFG tidak sesuai struktur entri 16 byte.']);
 const entri=[];
 for(let o=44;o<b.length;o+=16){
  const basis=u64(v,o),segmen=u16(v,o+8),busAwal=b[o+10],busAkhir=b[o+11];
  if(basis===0n||basis%(1n<<20n)!==0n||busAwal>busAkhir)return hasil(['Entri MCFG tidak valid pada offset '+o+'.']);
  entri.push({basis,segmen,busAwal,busAkhir,panjangJendela:BigInt(busAkhir-busAwal+1)<<20n});
 }
 return hasil([],{entri,jumlah:entri.length});
}
export function uraikanMadt(input){
 const s=validasiTabelSdt(input,'APIC');if(!s.valid)return s;
 const b=s.bytes;if(b.length<44)return hasil(['Tabel MADT terlalu pendek.']);
 const v=new DataView(b.buffer,b.byteOffset,b.byteLength),daftar=[],errors=[];
 const localApicAlamat=BigInt(u32(v,36)),flags=u32(v,40);let o=44;
 while(o<b.length){
  if(o+2>b.length){errors.push('Header entri MADT terpotong.');break;}
  const type=b[o],length=b[o+1];if(length<2||o+length>b.length){errors.push('Panjang entri MADT tidak valid pada offset '+o+'.');break;}
  if(type===0&&length>=8)daftar.push({jenis:'LOCAL_APIC',processorId:b[o+2],apicId:b[o+3],flags:u32(v,o+4),enabled:!!(u32(v,o+4)&1),onlineCapable:!!(u32(v,o+4)&2)});
  else if(type===1&&length>=12)daftar.push({jenis:'IO_APIC',ioApicId:b[o+2],alamat:BigInt(u32(v,o+4)),gsiBase:u32(v,o+8)});
  else if(type===2&&length>=10)daftar.push({jenis:'INTERRUPT_SOURCE_OVERRIDE',bus:b[o+2],source:b[o+3],gsi:u32(v,o+4),flags:u16(v,o+8)});
  else if(type===5&&length>=12)daftar.push({jenis:'LOCAL_APIC_ADDRESS_OVERRIDE',alamat:u64(v,o+4)});
  else daftar.push({jenis:'ENTRI_TIDAK_DIKENAL',type,length});
  o+=length;
 }
 return hasil(errors,{localApicAlamat,flags,entri:daftar,jumlah:daftar.length});
}
export function uraikanFadt(input){
 const s=validasiTabelSdt(input,'FACP');if(!s.valid)return s;
 const b=s.bytes,v=new DataView(b.buffer,b.byteOffset,b.byteLength);
 if(b.length<44)return hasil(['Tabel FADT terlalu pendek untuk field dasar.']);
 const info={firmwareCtrl:BigInt(u32(v,36)),dsdtAlamat:BigInt(u32(v,40))};
 if(b.length>=148)info.flags=u32(v,112);
 if(b.length>=148)info.hardwareReduced=!!(info.flags&(1<<20));
 if(b.length>=148)info.lowPowerS0Idle=!!(info.flags&(1<<21));
 if(b.length>=148)info.resetRegisterTersedia=!!(info.flags&(1<<10));
 if(b.length>=148)info.resetValue=b[128];
 if(b.length>=148)info.xFirmwareCtrl=u64(v,132);
 if(b.length>=148)info.xDsdtAlamat=u64(v,140);
 return hasil([],{informasi:info});
}
export function buatAcpiFirmware({bacaMemori,kandidatRsdp=[]}={}){
 if(typeof bacaMemori!=='function')throw new TypeError('bacaMemori wajib berupa fungsi.');
 let status=null,tabel=[],mcfg=[],madt=null,fadt=null,rsdp=null;
 async function inisialisasi(){
  const ditemukan=await temukanRsdp({bacaMemori,kandidatAlamat:kandidatRsdp});
  if(!ditemukan.valid)return ditemukan;
  rsdp={alamat:ditemukan.alamat,...ditemukan.rsdp};
  const rootAddress=rsdp.revision>=2&&rsdp.xsdtAlamat!==0n?rsdp.xsdtAlamat:rsdp.rsdtAlamat;
  if(rootAddress===0n)return hasil(['RSDT/XSDT tidak memiliki alamat fisik yang valid.']);
  const root=await bacaTabelSdt({alamat:rootAddress,bacaMemori});
  if(!root.valid)return root;
  const isXsdt=root.tabel.signature==='XSDT',isRsdt=root.tabel.signature==='RSDT';
  if(!isXsdt&&!isRsdt)return hasil(['Root table harus berupa XSDT atau RSDT.']);
  const width=isXsdt?8:4,payload=root.tabel.bytes.subarray(36);
  if(payload.length%width!==0)return hasil(['Daftar alamat root table tidak sejajar.']);
  const v=new DataView(payload.buffer,payload.byteOffset,payload.byteLength),addresses=[];
  for(let o=0;o<payload.length;o+=width){const a=isXsdt?u64(v,o):BigInt(u32(v,o));if(a!==0n)addresses.push(a);}
  const ditemukanTabel=[],gagal=[];
  for(const alamat of addresses){
   const t=await bacaTabelSdt({alamat,bacaMemori});
   if(!t.valid){gagal.push({alamat:hex(alamat),errors:t.errors});continue;}
   ditemukanTabel.push({alamat,signature:t.tabel.signature,revision:t.tabel.revision,panjang:t.tabel.panjang});
   if(t.tabel.signature==='MCFG'){const m=uraikanMcfg(t.tabel.bytes);if(m.valid)mcfg.push(...m.entri);else gagal.push({alamat:hex(alamat),errors:m.errors});}
   if(t.tabel.signature==='APIC'){const m=uraikanMadt(t.tabel.bytes);if(m.valid)madt=m;else gagal.push({alamat:hex(alamat),errors:m.errors});}
   if(t.tabel.signature==='FACP'){const f=uraikanFadt(t.tabel.bytes);if(f.valid)fadt=f;else gagal.push({alamat:hex(alamat),errors:f.errors});}
  }
  tabel=ditemukanTabel;status={root:isXsdt?'XSDT':'RSDT',jumlahTabel:tabel.length,jumlahMCFG:mcfg.length,jumlahGagal:gagal.length};
  return hasil([],{rsdp,root:status,tabel,mcfg,madt,fadt,gagal});
 }
 return {inisialisasi,ringkasan(){return status?{...status,rsdp,tabel:[...tabel],mcfg:[...mcfg],madt,fadt}:hasil(['ACPI belum diinisialisasi.']);}};
}
