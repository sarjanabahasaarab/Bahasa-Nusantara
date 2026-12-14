const hasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const integer=(v,min,max)=>Number.isInteger(v)&&v>=min&&v<=max;
const objek=v=>v!==null&&typeof v==='object'&&!Array.isArray(v);
const U64_MAX=(1n<<64n)-1n;
const KODE_EXCEPTION_ERROR=new Set([8,10,11,12,13,14,17,21,29,30]);
const NAMA_EXCEPTION=[
 'Divide Error (#DE)','Debug (#DB)','Non-maskable Interrupt (NMI)','Breakpoint (#BP)',
 'Overflow (#OF)','Bound Range Exceeded (#BR)','Invalid Opcode (#UD)','Device Not Available (#NM)',
 'Double Fault (#DF)','Coprocessor Segment Overrun (legacy)','Invalid TSS (#TS)','Segment Not Present (#NP)',
 'Stack-Segment Fault (#SS)','General Protection Fault (#GP)','Page Fault (#PF)','Reserved',
 'x87 Floating-Point Exception (#MF)','Alignment Check (#AC)','Machine Check (#MC)','SIMD Floating-Point Exception (#XM)',
 'Virtualization Exception (#VE)','Control Protection Exception (#CP)','Reserved','Reserved','Reserved','Reserved','Reserved','Reserved',
 'Hypervisor Injection Exception (#HV)','VMM Communication Exception (#VC)','Security Exception (#SX)','Reserved'
];
const tipeGate={INTERRUPT:0xE,TRAP:0xF};
function kanonis(a){
 if(typeof a!=='bigint'||a<0n||a>U64_MAX)return false;
 const high=a>>48n,sign=(a>>47n)&1n;
 return sign===0n?high===0n:high===0xffffn;
}
function validasiSelector(v){return integer(v,0,0xffff)&&(v&4)===0&&(v&3)===0;}
function validasiIST(v){return integer(v,0,7);}
function validasiDPL(v){return integer(v,0,3);}
function encodeGate(g){
 const a=g.offset;
 return {offsetLow:Number(a&0xffffn),selector:g.selector,ist:g.ist,
  typeAttributes:(g.present?0x80:0)|(g.dpl<<5)|g.type,
  offsetMiddle:Number((a>>16n)&0xffffn),offsetHigh:Number((a>>32n)&0xffffffffn),reserved:0};
}
function bytesGate(g){
 const b=new Uint8Array(16),v=new DataView(b.buffer),d=encodeGate(g);
 v.setUint16(0,d.offsetLow,true);v.setUint16(2,d.selector,true);
 b[4]=d.ist&7;b[5]=d.typeAttributes;v.setUint16(6,d.offsetMiddle,true);
 v.setUint32(8,d.offsetHigh,true);v.setUint32(12,0,true);return b;
}
export function buatIDT({alamatBasis=0xffff_ffff_8000_1000n,selectorKernel=0x08,backend=null}={}){
 if(!kanonis(alamatBasis))throw new TypeError('Alamat basis IDT harus alamat kanonis x86_64.');
 if(!validasiSelector(selectorKernel)||selectorKernel===0)throw new TypeError('Selector kode kernel tidak valid.');
 if(backend!==null&&(!objek(backend)||typeof backend.lidt!=='function'))throw new TypeError('Backend IDT harus menyediakan fungsi lidt.');
 const gates=Array(256).fill(null),handlers=new Map(),diagnostics=[];
 let loaded=false,loadCount=0;
 function setGate(vector,offset,{selector=selectorKernel,ist=0,jenis='INTERRUPT',dpl=0,present=true,replace=false}={}){
  if(!integer(vector,0,255))return hasil(['Vector IDT harus 0–255.']);
  if(!kanonis(offset)||offset===0n)return hasil(['Alamat ISR harus alamat kanonis non-zero.']);
  if(!validasiSelector(selector)||selector===0)return hasil(['Selector segmen kode tidak valid atau RPL bukan Ring 0.']);
  if(!validasiIST(ist))return hasil(['IST harus bernilai 0–7.']);
  if(!validasiDPL(dpl))return hasil(['DPL harus bernilai 0–3.']);
  if(!['INTERRUPT','TRAP'].includes(jenis))return hasil(['Jenis gate harus INTERRUPT atau TRAP.']);
  if(typeof present!=='boolean')return hasil(['Flag present harus boolean.']);
  if(gates[vector]&&!replace)return hasil(['Gate vector sudah terisi; gunakan replace secara eksplisit.']);
  const g={vector,offset,selector,ist,jenis,type:tipeGate[jenis],dpl,present};
  gates[vector]=g;return hasil([],{gate:{...g,offsetHex:'0x'+offset.toString(16)}});
 }
 function registerHandler(vector,handler){
  if(!integer(vector,0,255))return hasil(['Vector handler harus 0–255.']);
  if(typeof handler!=='function')return hasil(['Handler harus berupa fungsi.']);
  if(handlers.has(vector))return hasil(['Handler vector sudah terdaftar.']);
  handlers.set(vector,handler);return hasil([],{vector});
 }
 function descriptor(){
  return {limit:4095,base:alamatBasis,jumlahGate:256,ukuranGate:16,arsitektur:'x86_64'};
 }
 async function load(){
  for(let i=0;i<256;i++)if(!gates[i]||!gates[i].present)return hasil(['IDT belum lengkap: gate '+i+' tidak tersedia atau tidak present.']);
  const d=descriptor();
  if(backend){try{const r=await backend.lidt(d);if(r===false||r?.valid===false)return hasil(r?.errors??['Backend LIDT menolak descriptor.']);}catch(e){return hasil(['Backend LIDT gagal: '+(e?.message??String(e))]);}}
  loaded=true;loadCount++;return hasil([],{idtr:d,loaded:true,loadCount});
 }
 function dispatch(vector,{errorCode=0n,registers={},cr2FaultAddress=null,cs=0x08,isUserMode=false,metadata={}}={}){
  if(!loaded)return hasil(['IDT belum dimuat.']);
  if(!integer(vector,0,255))return hasil(['Vector exception/interrupt tidak valid.']);
  const gate=gates[vector];if(!gate||!gate.present)return hasil(['Gate tidak tersedia atau tidak present.']);
  let code;try{code=BigInt(errorCode);}catch{return hasil(['Error code harus dapat dikonversi menjadi bigint.']);}
  if(code<0n||code>U64_MAX)return hasil(['Error code di luar rentang 64-bit.']);
  if(KODE_EXCEPTION_ERROR.has(vector)&&errorCode===undefined)return hasil(['Exception ini membutuhkan error code dari CPU.']);
  if(vector===14&&cr2FaultAddress!==null&&!kanonis(cr2FaultAddress))return hasil(['Alamat CR2 harus kanonis.']);
  const frame={vector,nama:NAMA_EXCEPTION[vector]??'Interrupt eksternal',errorCode:code,
   errorCodeDariCpu:KODE_EXCEPTION_ERROR.has(vector),registers:{...registers},cr2FaultAddress,
   cs,isUserMode:Boolean(isUserMode),metadata:{...metadata},gate:{selector:gate.selector,ist:gate.ist,jenis:gate.jenis,dpl:gate.dpl}};
  const handler=handlers.get(vector);
  if(!handler)return hasil(['Handler untuk vector '+vector+' belum terdaftar.'],{frame});
  try{const value=handler(frame);diagnostics.push({vector,berhasil:true});return hasil([],{frame,ditangani:true,nilai:value});}
  catch(e){const error=e?.message??String(e);diagnostics.push({vector,berhasil:false,error});return hasil(['Handler ISR gagal: '+error],{frame,ditangani:false,error});}
 }
 return {
  setGate,registerHandler,getGate:v=>integer(v,0,255)&&gates[v]?{...gates[v]}:null,
  getDescriptor:v=>integer(v,0,255)&&gates[v]?encodeGate(gates[v]):null,
  getGateBytes:v=>integer(v,0,255)&&gates[v]?bytesGate(gates[v]):null,
  descriptor,async load,dispatch,
  isLoaded:()=>loaded,
  jumlahGate:()=>gates.filter(Boolean).length,
  daftarGate:()=>gates.map((g,i)=>g?{...g,vector:i}:null).filter(Boolean),
  diagnostics:()=>diagnostics.map(x=>({...x})),
  resetLoad(){loaded=false;return hasil([],{loaded});},
  status:()=>({loaded,jumlahGate:gates.filter(Boolean).length,jumlahHandler:handlers.size,loadCount,alamatBasis})
 };
}
export function pasangGateStandar(idt,{alamatStubAwal=0xffff_ffff_8000_2000n,jarakStub=16n,selector=0x08}={}){
 if(!idt||typeof idt.setGate!=='function')return hasil(['Objek IDT tidak valid.']);
 if(!kanonis(alamatStubAwal)||alamatStubAwal===0n||typeof jarakStub!=='bigint'||jarakStub<16n)return hasil(['Alamat atau jarak stub ISR tidak valid.']);
 const dipasang=[];
 for(let vector=0;vector<256;vector++){
  const offset=alamatStubAwal+BigInt(vector)*jarakStub;
  const r=idt.setGate(vector,offset,{selector,jenis:vector===3||vector===4?'TRAP':'INTERRUPT',dpl:vector===3||vector===4?3:0,ist:vector===8?1:0});
  if(!r.valid)return hasil(r.errors,{dipasang});
  dipasang.push(vector);
 }
 return hasil([],{jumlah:dipasang.length,vectorAwal:0,vectorAkhir:255});
}
export function pasangHandlerExceptionStandar(idt,callbacks={}){
 if(!idt||typeof idt.registerHandler!=='function')return hasil(['Objek IDT tidak valid.']);
 const dipasang=[],gagal=[];
 for(let v=0;v<32;v++){
  const callback=callbacks[v]??(frame=>({diterima:true,vector:frame.vector,nama:frame.nama}));
  const r=idt.registerHandler(v,callback);
  if(r.valid)dipasang.push(v);else gagal.push({vector:v,errors:r.errors});
 }
 return hasil(gagal.map(x=>'Vector '+x.vector+': '+x.errors.join('; ')),{dipasang,gagal});
}
export function buatKerangkaISR({idt,interruptController=null}={}){
 if(!idt||typeof idt.dispatch!=='function')throw new TypeError('IDT wajib disediakan.');
 return {
  kirim(vector,frame={}){
   const r=idt.dispatch(vector,frame);
   if(!r.valid)return r;
   return hasil([],{vector,ditangani:true,frame:r.frame,nilai:r.nilai});
  },
  hubungkanVectorKeController(vector,{handlerData=()=>({})}={}){
   if(!interruptController||typeof interruptController.daftarkanHandler!=='function')return hasil(['Interrupt Controller Phase 25 tidak tersedia.']);
   if(typeof handlerData!=='function')return hasil(['handlerData harus berupa fungsi.']);
   return interruptController.daftarkanHandler(vector,async data=>{
    const r=idt.dispatch(vector,{metadata:data});
    if(!r.valid)throw new Error(r.errors.join('; '));
    return handlerData(r.frame);
   });
  }
 };
}
export const INFORMASI_EXCEPTION=Object.freeze(NAMA_EXCEPTION.map((nama,vector)=>({vector,nama,membawaErrorCode:KODE_EXCEPTION_ERROR.has(vector)})));
