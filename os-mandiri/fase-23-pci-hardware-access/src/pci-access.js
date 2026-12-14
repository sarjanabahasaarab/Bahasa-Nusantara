const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const integer=(v,min,max)=>Number.isInteger(v)&&v>=min&&v<=max;
function validasiBdf(bus,dev,fn,offset,width=4){
 if(!integer(bus,0,255)||!integer(dev,0,31)||!integer(fn,0,7))return 'Alamat BDF tidak valid.';
 if(!integer(offset,0,4095)||offset%width!==0||offset+width>4096)return 'Offset konfigurasi tidak valid atau tidak sejajar.';
 return null;
}
const u32=v=>{if(!Number.isInteger(v)||v<0||v>0xffffffff)throw new Error('Nilai register harus berupa bilangan 32-bit unsigned.');return v>>>0;};
export function buatEcam({basis,busAwal=0,busAkhir=255,segmen=0,bacaMemori32,tulisMemori32=null,registerTulisDiizinkan=[4]}={}){
 if(typeof bacaMemori32!=='function')throw new TypeError('bacaMemori32 wajib berupa fungsi.');
 if(typeof basis!=='bigint'&&(!Number.isSafeInteger(basis)||basis<0))throw new TypeError('Basis ECAM harus berupa alamat integer aman atau BigInt.');
 if(!integer(busAwal,0,255)||!integer(busAkhir,busAwal,255)||!integer(segmen,0,65535))throw new RangeError('Rentang bus atau nomor segmen ECAM tidak valid.');
 if(!Array.isArray(registerTulisDiizinkan)||registerTulisDiizinkan.some(x=>!integer(x,0,4092)||x%4!==0))throw new TypeError('Daftar register tulis ECAM tidak valid.');
 const base=BigInt(basis),izin=new Set(registerTulisDiizinkan);
 function alamat(bus,dev,fn,offset){const e=validasiBdf(bus,dev,fn,offset,4);if(e)throw new RangeError(e);if(bus<busAwal||bus>busAkhir)throw new RangeError('Bus berada di luar rentang ECAM.');return base+(BigInt(bus-busAwal)<<20n)+(BigInt(dev)<<15n)+(BigInt(fn)<<12n)+BigInt(offset);}
 return {
  jenis:'ECAM',segmen,busAwal,busAkhir,
  alamatKonfigurasi(bus,dev,fn,offset=0){try{return hasil([],{alamat:'0x'+alamat(bus,dev,fn,offset).toString(16)});}catch(e){return hasil([e.message]);}},
  baca32(bus,dev,fn,offset){try{const a=alamat(bus,dev,fn,offset),v=u32(bacaMemori32(a));return hasil([],{nilai:v,alamat:'0x'+a.toString(16)});}catch(e){return hasil([e.message]);}},
  tulis32(bus,dev,fn,offset,value){try{const a=alamat(bus,dev,fn,offset);if(typeof tulisMemori32!=='function')throw new Error('Backend ECAM hanya-baca.');if(!izin.has(offset))throw new Error('Register konfigurasi tidak termasuk daftar tulis yang diizinkan.');const v=u32(value);tulisMemori32(a,v);return hasil([],{alamat:'0x'+a.toString(16),nilai:v});}catch(e){return hasil([e.message]);}}
 };
}
export function buatCf8Cfc({bacaPort32,tulisPort32,registerTulisDiizinkan=[4]}={}){
 if(typeof bacaPort32!=='function'||typeof tulisPort32!=='function')throw new TypeError('Backend CF8/CFC membutuhkan bacaPort32 dan tulisPort32.');
 if(!Array.isArray(registerTulisDiizinkan)||registerTulisDiizinkan.some(x=>!integer(x,0,252)||x%4!==0))throw new TypeError('Daftar register tulis CF8/CFC tidak valid.');
 const izin=new Set(registerTulisDiizinkan);
 function alamat(bus,dev,fn,offset){const e=validasiBdf(bus,dev,fn,offset,4);if(e)throw new RangeError(e);if(offset>252)throw new RangeError('CF8/CFC hanya mendukung ruang konfigurasi 256 byte pertama.');return (0x80000000|((bus&255)<<16)|((dev&31)<<11)|((fn&7)<<8)|(offset&0xfc))>>>0;}
 function baca(bus,dev,fn,offset){const a=alamat(bus,dev,fn,offset);tulisPort32(0xcf8,a);return u32(bacaPort32(0xcfc));}
 return {
  jenis:'CF8_CFC',segmen:0,busAwal:0,busAkhir:255,
  alamatKonfigurasi(bus,dev,fn,offset=0){try{return hasil([],{alamat:alamat(bus,dev,fn,offset),portAlamat:0xcf8,portData:0xcfc});}catch(e){return hasil([e.message]);}},
  baca32(bus,dev,fn,offset){try{return hasil([],{nilai:baca(bus,dev,fn,offset)});}catch(e){return hasil([e.message]);}},
  tulis32(bus,dev,fn,offset,value){try{if(!izin.has(offset))throw new Error('Register konfigurasi tidak termasuk daftar tulis yang diizinkan.');const a=alamat(bus,dev,fn,offset),v=u32(value);tulisPort32(0xcf8,a);tulisPort32(0xcfc,v);return hasil([],{nilai:v,alamat:a});}catch(e){return hasil([e.message]);}}
 };
}
export function buatPciAccess({backend,modeLebar=true}={}){
 if(!backend||typeof backend.baca32!=='function'||typeof backend.tulis32!=='function')throw new TypeError('Backend PCI harus menyediakan baca32 dan tulis32.');
 function baca(bus,dev,fn,offset,lebar=32){
  const width=lebar/8,e=validasiBdf(bus,dev,fn,offset,width);if(e)return hasil([e]);
  if(![8,16,32].includes(lebar))return hasil(['Lebar akses harus 8, 16, atau 32 bit.']);
  const base=offset&~3,shift=(offset&3)*8;
  if(shift+lebar>32)return hasil(['Akses register melintasi batas DWORD tidak didukung.']);
  const r=backend.baca32(bus,dev,fn,base);if(!r.valid)return r;
  const mask=lebar===32?0xffffffff:(2**lebar)-1;
  return hasil([],{nilai:lebar===32?(r.nilai>>>0):((r.nilai>>>shift)&mask),lebar,offset});
 }
 function tulis(bus,dev,fn,offset,nilai,lebar=32){
  const width=lebar/8,e=validasiBdf(bus,dev,fn,offset,width);if(e)return hasil([e]);
  if(![8,16,32].includes(lebar))return hasil(['Lebar akses harus 8, 16, atau 32 bit.']);
  const mask=lebar===32?0xffffffff:(2**lebar)-1;
  if(!Number.isInteger(nilai)||nilai<0||nilai>mask)return hasil(['Nilai tidak sesuai dengan lebar akses.']);
  const base=offset&~3,shift=(offset&3)*8;
  if(shift+lebar>32)return hasil(['Akses register melintasi batas DWORD tidak didukung.']);
  if(lebar===32)return backend.tulis32(bus,dev,fn,base,nilai>>>0);
  const lama=backend.baca32(bus,dev,fn,base);if(!lama.valid)return lama;
  const fieldMask=(mask<<shift)>>>0,baru=((lama.nilai&(~fieldMask))|((nilai<<shift)&fieldMask))>>>0;
  return backend.tulis32(bus,dev,fn,base,baru);
 }
 return {
  jenisBackend:backend.jenis??'CUSTOM',
  bacaKonfigurasi32(bus,dev,fn,offset){return baca(bus,dev,fn,offset,32);},
  bacaKonfigurasi(bus,dev,fn,offset,lebar=32){return baca(bus,dev,fn,offset,lebar);},
  tulisKonfigurasi(bus,dev,fn,offset,nilai,lebar=32){return tulis(bus,dev,fn,offset,nilai,lebar);},
  alamatKonfigurasi(bus,dev,fn,offset=0){return typeof backend.alamatKonfigurasi==='function'?backend.alamatKonfigurasi(bus,dev,fn,offset):hasil(['Backend tidak menyediakan alamat konfigurasi.']);}
 };
}
export function buatBackendSimulasi({perangkat=[]}={}){
 const ruang=new Map(),key=(b,d,f,o)=>[b,d,f,o].join(':');
 for(const p of perangkat){const b=p.bus??0,d=p.perangkat??0,f=p.fungsi??0;for(const [o,v] of Object.entries(p.register??{}))ruang.set(key(b,d,f,Number(o)),u32(v));}
 return {
  jenis:'SIMULASI',
  baca32(b,d,f,o){return hasil([],{nilai:ruang.get(key(b,d,f,o))??0xffffffff});},
  tulis32(b,d,f,o,v){ruang.set(key(b,d,f,o),u32(v));return hasil([],{nilai:v>>>0});},
  atur(bus,dev,fn,offset,nilai){ruang.set(key(bus,dev,fn,offset),u32(nilai));}
 };
}
export function buatEcamDariMcfg({entri,bacaMemori32,tulisMemori32=null,registerTulisDiizinkan=[4]}={}){
 if(!entri||!integer(entri.segmen,0,65535)||!integer(entri.busAwal,0,255)||!integer(entri.busAkhir,entri.busAwal,255)||entri.basis===undefined)return hasil(['Entri ACPI MCFG tidak valid.']);
 try{return hasil([],{backend:buatEcam({basis:entri.basis,busAwal:entri.busAwal,busAkhir:entri.busAkhir,segmen:entri.segmen,bacaMemori32,tulisMemori32,registerTulisDiizinkan})});}catch(e){return hasil([e.message]);}
}
