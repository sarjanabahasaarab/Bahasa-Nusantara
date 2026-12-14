const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const integer=(v,min,max)=>Number.isInteger(v)&&v>=min&&v<=max;
const objek=v=>v!==null&&typeof v==='object'&&!Array.isArray(v);
const salin=v=>structuredClone(v);
const VECTOR_AWAL=0x40,VECTOR_AKHIR=0xdf;
const hex=v=>'0x'+Number(v).toString(16).padStart(2,'0');
function decodeFlags(flags){
 const p=flags&3,t=(flags>>2)&3;
 if(p===2||t===2)return null;
 return {polaritas:p===3?'LOW':'HIGH',pemicu:t===3?'LEVEL':'EDGE'};
}
function topologiDariMadt(madt,{jumlahPinIoApic=24}={}){
 if(!objek(madt)||!Array.isArray(madt.entri))return hasil(['Data MADT Phase 24 tidak valid.']);
 if(!integer(jumlahPinIoApic,1,256))return hasil(['Jumlah pin I/O APIC harus 1–256.']);
 const ioApic=[],localApic=[],override=new Map(),errors=[];
 for(const e of madt.entri){
  if(e.jenis==='LOCAL_APIC'&&e.enabled)localApic.push({processorId:e.processorId,apicId:e.apicId});
  if(e.jenis==='IO_APIC'){
   if(!integer(e.ioApicId,0,255)||typeof e.alamat!=='bigint'||e.alamat<=0n||!integer(e.gsiBase,0,0xffffffff)){errors.push('Entri IO APIC MADT tidak valid.');continue;}
   if(ioApic.some(x=>x.ioApicId===e.ioApicId||x.gsiBase===e.gsiBase)){errors.push('ID atau basis GSI IO APIC duplikat.');continue;}
   ioApic.push({ioApicId:e.ioApicId,alamat:e.alamat,gsiBase:e.gsiBase,gsiAkhir:e.gsiBase+jumlahPinIoApic-1});
  }
  if(e.jenis==='INTERRUPT_SOURCE_OVERRIDE'){
   const mode=decodeFlags(e.flags);
   if(e.bus!==0||!integer(e.source,0,255)||!integer(e.gsi,0,0xffffffff)||!mode){errors.push('Interrupt Source Override MADT tidak valid atau memakai flags reserved.');continue;}
   if(override.has(e.source)){errors.push('Source IRQ override duplikat: '+e.source);continue;}
   override.set(e.source,{irq:e.source,gsi:e.gsi,...mode});
  }
 }
 ioApic.sort((a,b)=>a.gsiBase-b.gsiBase);
 for(let i=1;i<ioApic.length;i++)if(ioApic[i].gsiBase<=ioApic[i-1].gsiAkhir)errors.push('Rentang GSI antar IO APIC bertumpang tindih.');
 const localApicAlamat=madt.entri.find(e=>e.jenis==='LOCAL_APIC_ADDRESS_OVERRIDE')?.alamat??madt.localApicAlamat;
 if(typeof localApicAlamat!=='bigint'||localApicAlamat<=0n)errors.push('Alamat Local APIC tidak valid.');
 return hasil(errors,{localApicAlamat,localApic,ioApic,override:[...override.values()]});
}
export function buatPengendaliInterupsi({backend,driverRegistry=null,vectorAwal=VECTOR_AWAL,vectorAkhir=VECTOR_AKHIR}={}){
 if(!objek(backend))throw new TypeError('Backend interrupt wajib berupa objek.');
 for(const m of ['tulisLocalApic','tulisIoApic','kirimEoi'])if(typeof backend[m]!=='function')throw new TypeError('Backend interrupt wajib menyediakan '+m+'.');
 if(!integer(vectorAwal,0x20,0xdf)||!integer(vectorAkhir,vectorAwal,0xdf))throw new RangeError('Rentang vector interrupt tidak valid.');
 const vectors=new Map(),routes=new Map(),handlers=new Map(),masked=new Set(),audit=[];
 let topology=null,aktif=false,sequence=0;
 const catat=(kode,data={})=>{audit.push({urutan:++sequence,kode,...data});if(audit.length>1000)audit.shift();};
 function alokasi(){for(let v=vectorAwal;v<=vectorAkhir;v++)if(!vectors.has(v)){vectors.set(v,true);return v;}return null;}
 function cariIoApic(gsi){return topology?.ioApic.find(x=>gsi>=x.gsiBase&&gsi<=x.gsiAkhir)??null;}
 async function panggil(fn,...args){try{const r=await fn(...args);if(r===false||r?.valid===false)throw new Error(r?.errors?.join('; ')||'Backend menolak operasi.');return hasil([],{hasil:r});}catch(e){return hasil(['Operasi backend gagal: '+(e?.message??String(e))]);}}
 async function programRoute(route,mask){
  const io=cariIoApic(route.gsi);if(!io)return hasil(['GSI tidak dipetakan ke IO APIC.']);
  const r=await panggil(backend.tulisIoApic,{ioApicId:io.ioApicId,alamat:io.alamat,gsi:route.gsi,vector:route.vector,masked:mask,polaritas:route.polaritas,pemicu:route.pemicu,destinationApicId:route.destinationApicId});
  return r;
 }
 return {
  inisialisasi(madt,opsi={}){
   if(aktif)return hasil([],{status:'AKTIF',topologi:salin(topology)});
   const t=topologiDariMadt(madt,opsi);if(!t.valid)return t;
   topology=t;catat('TOPOLOGY_LOADED',{ioApic:topology.ioApic.length,localApic:topology.localApic.length});
   return hasil([],{status:'SIAP',topologi:salin(topology)});
  },
  async aktifkan(){
   if(!topology)return hasil(['Topologi MADT harus dimuat sebelum controller diaktifkan.']);
   const r=await panggil(backend.tulisLocalApic,{alamat:topology.localApicAlamat,aktif:true});
   if(!r.valid)return r;aktif=true;catat('CONTROLLER_ENABLED');return hasil([],{status:'AKTIF'});
  },
  alokasikanVector(){
   const vector=alokasi();if(vector===null)return hasil(['Vector interrupt habis.']);
   catat('VECTOR_ALLOCATED',{vector});return hasil([],{vector,hex:hex(vector)});
  },
  lepaskanVector(vector){
   if(!integer(vector,vectorAwal,vectorAkhir)||!vectors.has(vector))return hasil(['Vector tidak dialokasikan oleh controller ini.']);
   if([...routes.values()].some(r=>r.vector===vector))return hasil(['Vector masih digunakan oleh rute interrupt.']);
   vectors.delete(vector);handlers.delete(vector);catat('VECTOR_RELEASED',{vector});return hasil([],{vector});
  },
  daftarkanHandler(vector,handler){
   if(!vectors.has(vector))return hasil(['Vector belum dialokasikan.']);
   if(typeof handler!=='function')return hasil(['Handler harus berupa fungsi.']);
   if(handlers.has(vector))return hasil(['Handler untuk vector sudah terdaftar.']);
   handlers.set(vector,handler);catat('HANDLER_REGISTERED',{vector});return hasil([],{vector});
  },
  async daftarkanRute({id,irq,gsi=null,vector=null,polaritas='HIGH',pemicu='EDGE',destinationApicId=null,driver=null}={}){
   if(!aktif)return hasil(['Controller belum aktif.']);
   if(typeof id!=='string'||!/^[a-z][a-z0-9.-]{1,63}$/.test(id)||routes.has(id))return hasil(['ID rute tidak valid atau sudah digunakan.']);
   if(!integer(irq,0,255)||!['HIGH','LOW'].includes(polaritas)||!['EDGE','LEVEL'].includes(pemicu))return hasil(['Parameter IRQ, polaritas, atau pemicu tidak valid.']);
   const ov=topology.override.find(x=>x.irq===irq),target=gsi??ov?.gsi??irq;
   if(!integer(target,0,0xffffffff)||!cariIoApic(target))return hasil(['GSI tidak tercakup oleh rentang IO APIC dari MADT.']);
   if(ov&&(polaritas!=='HIGH'||pemicu!=='EDGE')&& (polaritas!==ov.polaritas||pemicu!==ov.pemicu))return hasil(['Konfigurasi rute bertentangan dengan MADT override.']);
   const v=vector??alokasi();
   if(!integer(v,vectorAwal,vectorAkhir))return hasil(['Vector berada di luar rentang yang dapat digunakan.']);
   if(vectors.has(v)&&vector===null)return hasil(['Gagal mengalokasikan vector.']);
   if(vector!==null&&vectors.has(v))return hasil(['Vector sudah digunakan.']);
   if(!vectors.has(v))vectors.set(v,true);
   const route={id,irq,gsi:target,vector:v,polaritas:ov?.polaritas??polaritas,pemicu:ov?.pemicu??pemicu,destinationApicId};
   const programmed=await programRoute(route,true);if(!programmed.valid){if(vector===null)vectors.delete(v);return programmed;}
   routes.set(id,route);masked.add(id);catat('ROUTE_REGISTERED',{...route});
   return hasil([],{rute:salin(route),masked:true});
  },
  async bukaMask(id){
   const r=routes.get(id);if(!r)return hasil(['Rute tidak ditemukan.']);
   const p=await programRoute(r,false);if(!p.valid)return p;masked.delete(id);catat('ROUTE_UNMASKED',{id});return hasil([],{id,masked:false});
  },
  async pasangMask(id){
   const r=routes.get(id);if(!r)return hasil(['Rute tidak ditemukan.']);
   const p=await programRoute(r,true);if(!p.valid)return p;masked.add(id);catat('ROUTE_MASKED',{id});return hasil([],{id,masked:true});
  },
  async dispatch(vector,data={}){
   if(!aktif)return hasil(['Controller belum aktif.']);
   if(!vectors.has(vector))return hasil(['Vector tidak dikenal.']);
   const route=[...routes.values()].find(r=>r.vector===vector);
   if(route&&masked.has(route.id))return hasil(['Interrupt diabaikan karena rute sedang dimask.'],{diabaikan:true});
   const handler=handlers.get(vector);if(!handler)return hasil(['Handler vector tidak ditemukan.']);
   let handled=false,error=null;
   try{const r=await handler(salin(data));if(r===false||r?.valid===false)throw new Error(r?.errors?.join('; ')||'Handler melaporkan kegagalan.');handled=true;}
   catch(e){error=e?.message??String(e);}
   const eoi=await panggil(backend.kirimEoi,{vector,gsi:route?.gsi??null,apicId:route?.destinationApicId??null});
   catat('INTERRUPT_DISPATCHED',{vector,handled,error,eoi:eoi.valid});
   if(!eoi.valid)return hasil(eoi.errors,{vector,handled,error});
   if(error)return hasil(['Handler interrupt gagal: '+error],{vector,handled:false,eoi:true});
   return hasil([],{vector,handled:true,eoi:true});
  },
  async interupsiSpurious(vector=0xff){
   if(!integer(vector,0,255))return hasil(['Vector spurious tidak valid.']);
   catat('SPURIOUS_INTERRUPT',{vector});
   if(typeof backend.catatSpurious==='function')await panggil(backend.catatSpurious,{vector});
   return hasil([],{spurious:true,vector,eoiDikirim:false});
  },
  async teruskanKeDriver(nama,data={}){
   if(!driverRegistry||typeof driverRegistry.tanganiInterupsi!=='function')return hasil(['Driver Registry Phase 21 tidak tersedia.']);
   const r=await driverRegistry.tanganiInterupsi(nama,data);return r.valid?hasil([],{driver:nama,hasil:r}):r;
  },
  status(){return {aktif,topologi:topology?salin(topology):null,jumlahVector:vectors.size,jumlahRute:routes.size,jumlahHandler:handlers.size,jumlahDimask:masked.size};},
  daftarRute(){return [...routes.values()].map(r=>({...r,masked:masked.has(r.id)}));},
  verifikasi(){
   const e=[];for(const [id,r] of routes){if(id!==r.id)e.push('ID rute tidak konsisten.');if(!vectors.has(r.vector))e.push('Vector rute tidak dialokasikan: '+id);if(!cariIoApic(r.gsi))e.push('GSI rute tidak dipetakan: '+id);}
   for(const [v] of handlers)if(!vectors.has(v))e.push('Handler memakai vector yang tidak dialokasikan: '+v);
   return hasil(e,{...this.status()});
  },
  ambilAudit({batas=100}={}){if(!integer(batas,1,1000))return hasil(['Batas audit harus 1–1000.']);return hasil([],{audit:salin(audit.slice(-batas))});}
 };
}
export function buatBackendInterruptSimulasi(){
 const operasi=[];
 return {operasi,
  async tulisLocalApic(data){operasi.push({jenis:'LOCAL_APIC',...data});return {valid:true};},
  async tulisIoApic(data){operasi.push({jenis:'IO_APIC',...data});return {valid:true};},
  async kirimEoi(data){operasi.push({jenis:'EOI',...data});return {valid:true};},
  async catatSpurious(data){operasi.push({jenis:'SPURIOUS',...data});return {valid:true};}
 };
}
