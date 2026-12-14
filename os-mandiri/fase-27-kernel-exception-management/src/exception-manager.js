const buatHasil=(errors=[],data={})=>({valid:errors.length===0,errors,...data});
const bilBulat=(n,min,max)=>Number.isSafeInteger(n)&&n>=min&&n<=max;
const objek=v=>v!==null&&typeof v==='object'&&!Array.isArray(v);
const ERROR_CODE=new Set([8,10,11,12,13,14,17,21,29,30]);
const NAMA=[
 'Divide Error (#DE)','Debug (#DB)','Non-maskable Interrupt (#NMI)','Breakpoint (#BP)',
 'Overflow (#OF)','Bound Range Exceeded (#BR)','Invalid Opcode (#UD)','Device Not Available (#NM)',
 'Double Fault (#DF)','Coprocessor Segment Overrun','Invalid TSS (#TS)','Segment Not Present (#NP)',
 'Stack-Segment Fault (#SS)','General Protection Fault (#GP)','Page Fault (#PF)','Reserved',
 'x87 Floating-Point Exception (#MF)','Alignment Check (#AC)','Machine Check (#MC)','SIMD Floating-Point Exception (#XM)',
 'Virtualization Exception (#VE)','Control Protection Exception (#CP)','Reserved','Reserved','Reserved','Reserved','Reserved','Reserved',
 'Hypervisor Injection Exception (#HV)','VMM Communication Exception (#VC)','Security Exception (#SX)','Reserved'
];
const MASK64=(1n<<64n)-1n;
function bigint(v){try{const n=typeof v==='bigint'?v:BigInt(v);return n>=0n&&n<=MASK64?n:null;}catch{return null;}}
function namaMode(frame){return frame.isUserMode===true||((Number(frame.cs??0)&3)===3)?'PENGGUNA':'KERNEL';}
function decodePageFault(code,cr2){
 const c=bigint(code)??0n;
 return {present:(c&1n)!==0n,tulis:(c&2n)!==0n,modePengguna:(c&4n)!==0n,
  reservedBit:(c&8n)!==0n,instructionFetch:(c&16n)!==0n,protectionKey:(c&32n)!==0n,
  shadowStack:(c&64n)!==0n,sgx:(c&0x8000n)!==0n,alamatFault:cr2??null};
}
function salinFrame(f){
 const registers={};
 for(const [k,v] of Object.entries(f.registers??{})){
  const n=bigint(v);registers[k]=n===null?String(v):n;
 }
 return {vector:f.vector,nama:f.nama,errorCode:bigint(f.errorCode)??0n,
  registers,rip:bigint(f.registers?.rip??f.rip),rsp:bigint(f.registers?.rsp??f.rsp),
  rflags:bigint(f.registers?.rflags??f.rflags),cs:f.cs??null,ss:f.ss??null,
  cr2FaultAddress:bigint(f.cr2FaultAddress),isUserMode:namaMode(f)==='PENGGUNA',
  metadata:objek(f.metadata)?{...f.metadata}:{},gate:f.gate?{...f.gate}:null};
}
export function buatPengelolaExceptionKernel({
 idt,akhiriProses=null,karantinaProses=null,penangananPageFault=null,
 kapasitasDiagnostik=128,panicKernel=null,lanjutkanUserException=true
}={}){
 if(!idt||typeof idt.registerHandler!=='function')throw new TypeError('IDT Phase 26 wajib disediakan.');
 for(const [n,f] of Object.entries({akhiriProses,karantinaProses,penangananPageFault,panicKernel}))
  if(f!==null&&typeof f!=='function')throw new TypeError(n+' harus berupa fungsi atau null.');
 if(!bilBulat(kapasitasDiagnostik,1,10000))throw new RangeError('Kapasitas diagnostik harus 1–10000.');
 if(typeof lanjutkanUserException!=='boolean')throw new TypeError('Kebijakan user exception harus boolean.');
 const handlers=new Map(),diagnostik=[],audit=[];
 let urutan=0,panic=false,panicInfo=null,terdaftar=false;
 const statistik={diterima:0,ditangani:0,userDiisolasi:0,kernelPanic:0,gagal:0,pageFault:0};
 function catat(target,record){target.push({...record,urutan:++urutan,waktu:Date.now()});if(target.length>kapasitasDiagnostik)target.shift();}
 function rekam(frame,status,detail={}){
  const item={vector:frame.vector,nama:frame.nama,mode:namaMode(frame),status,errorCode:'0x'+frame.errorCode.toString(16),rip:frame.rip===null?null:'0x'+frame.rip.toString(16),rsp:frame.rsp===null?null:'0x'+frame.rsp.toString(16),cr2:frame.cr2FaultAddress===null?null:'0x'+frame.cr2FaultAddress.toString(16),...detail};
  catat(diagnostik,item);return item;
 }
 async function panggil(fn,arg,label){
  if(!fn)return {valid:true,diabaikan:true};
  try{const v=await fn(arg);if(v===false||v?.valid===false)return {valid:false,errors:v?.errors??[label+' ditolak.']};return {valid:true,hasil:v};}
  catch(e){return {valid:false,errors:[label+' gagal: '+(e?.message??String(e))]};}
 }
 async function tangani(frameInput){
  statistik.diterima++;
  if(!objek(frameInput)||!bilBulat(frameInput.vector,0,31)){
   statistik.gagal++;return buatHasil(['Kerangka exception atau vector 0–31 tidak valid.']);
  }
  const code=bigint(frameInput.errorCode??0n);
  if(code===null){statistik.gagal++;return buatHasil(['Error code harus bilangan unsigned 64-bit.']);}
  if(ERROR_CODE.has(frameInput.vector)&&frameInput.errorCode===undefined){
   statistik.gagal++;return buatHasil(['Exception ini membutuhkan error code dari CPU.']);
  }
  const frame=salinFrame({...frameInput,errorCode:code,nama:NAMA[frameInput.vector]});
  if(frameInput.vector===14&&frame.cr2FaultAddress===null){
   statistik.gagal++;return buatHasil(['Page Fault wajib menyertakan alamat CR2 yang valid.']);
  }
  if(frameInput.vector===14){
   statistik.pageFault++;
   const pf=decodePageFault(code,frame.cr2FaultAddress);
   const result=await panggil(penangananPageFault,{frame,detail:pf},'Penanganan page fault');
   if(result.valid&&result.hasil?.ditangani===true){
    statistik.ditangani++;const d=rekam(frame,'PAGE_FAULT_DITANGANI',{pageFault:pf});
    return buatHasil([],{status:'PAGE_FAULT_DITANGANI',frame,diagnostik:d,pageFault:pf});
   }
   if(result.valid&&result.diabaikan){
    // No page-fault backend: continue through the standard isolation policy.
   } else if(!result.valid){
    catat(audit,{aksi:'PAGE_FAULT_BACKEND_GAGAL',vector:14,errors:result.errors});
   }
  }
  const mode=namaMode(frame);
  if(mode==='PENGGUNA'){
   const pid=frame.metadata.pid??frame.metadata.prosesId;
   if(!bilBulat(pid,1,Number.MAX_SAFE_INTEGER)){
    statistik.gagal++;const d=rekam(frame,'USER_CONTEXT_INVALID');
    return buatHasil(['Exception User Mode tidak memiliki PID yang valid.'],{status:'DITOLAK',frame,diagnostik:d});
   }
   const info={pid,vector:frame.vector,nama:frame.nama,frame};
   if(!akhiriProses){
    const d=rekam(frame,'ISOLASI_TIDAK_TERSEDIA',{pid});
    catat(audit,{aksi:'USER_EXCEPTION_NO_TERMINATION_BACKEND',pid,vector:frame.vector});
    return buatHasil(['Callback akhiriProses belum dipasang; proses tidak boleh dianggap telah dihentikan.'],{status:'ISOLASI_TIDAK_TERSEDIA',frame,diagnostik:d});
   }
   const isolated=await panggil(karantinaProses,info,'Karantina proses');
   if(!isolated.valid){statistik.gagal++;const d=rekam(frame,'ISOLASI_GAGAL',{pid,errors:isolated.errors});return buatHasil(isolated.errors,{status:'ISOLASI_GAGAL',frame,diagnostik:d});}
   const terminated=await panggil(akhiriProses,info,'Pengakhiran proses');
   if(!terminated.valid){statistik.gagal++;const d=rekam(frame,'TERMINASI_GAGAL',{pid,errors:terminated.errors});return buatHasil(terminated.errors,{status:'ISOLASI_SEBAGIAN',frame,diagnostik:d});}
   statistik.userDiisolasi++;const d=rekam(frame,'PROSES_PENGGUNA_DIHENTIKAN',{pid});
   catat(audit,{aksi:'USER_EXCEPTION_ISOLATED',pid,vector:frame.vector});
   return buatHasil([],{status:'PROSES_DIHENTIKAN',frame,diagnostik:d,sistemTetapAktif:!panic,lanjutkan:lanjutkanUserException});
  }
  panic=true;statistik.kernelPanic++;
  panicInfo=rekam(frame,'KERNEL_PANIC',{alasan:'Exception terjadi pada Kernel Mode.'});
  catat(audit,{aksi:'KERNEL_PANIC',vector:frame.vector});
  const pr=await panggil(panicKernel,{frame,diagnostik:panicInfo},'Backend kernel panic');
  if(!pr.valid){statistik.gagal++;catat(audit,{aksi:'PANIC_BACKEND_GAGAL',errors:pr.errors});}
  return buatHasil([],{status:'KERNEL_PANIC',frame,diagnostik:panicInfo,sistemAman:false,backendPanic:pr.valid});
 }
 function daftarkanKeIDT(){
  if(terdaftar)return buatHasil(['Exception handler sudah didaftarkan ke IDT.']);
  const ok=[],gagal=[];
  for(let v=0;v<32;v++){
   const r=idt.registerHandler(v,frame=>tangani(frame));
   if(r?.valid)ok.push(v);else gagal.push({vector:v,errors:r?.errors??['Pendaftaran handler gagal.']});
  }
  if(gagal.length){for(const v of ok)handlers.delete(v);return buatHasil(gagal.map(x=>'Vector '+x.vector+': '+x.errors.join('; ')),{terdaftar:ok,gagal});}
  for(const v of ok)handlers.set(v,true);
  terdaftar=true;catat(audit,{aksi:'IDT_EXCEPTION_HANDLERS_REGISTERED',jumlah:ok.length});
  return buatHasil([],{jumlah:ok.length,vector:ok});
 }
 function verifikasi(){
  const errors=[];
  if(terdaftar&&handlers.size!==32)errors.push('Jumlah handler IDT tidak sama dengan 32.');
  if(diagnostik.length>kapasitasDiagnostik||audit.length>kapasitasDiagnostik)errors.push('Buffer diagnostik melampaui kapasitas.');
  if(panic&&panicInfo===null)errors.push('Status panic tidak memiliki diagnostik.');
  return buatHasil(errors,{terdaftar,jumlahHandler:handlers.size,diagnostik:diagnostik.length,audit:audit.length,panic});
 }
 return {
  tangani,daftarkanKeIDT,verifikasi,
  ambilDiagnostik:()=>diagnostik.map(x=>({...x})),
  ambilAudit:()=>audit.map(x=>({...x})),
  status:()=>({panic,panicInfo:panicInfo?{...panicInfo}:null,terdaftar,jumlahHandler:handlers.size,statistik:{...statistik}}),
  namaException:v=>bilBulat(v,0,31)?NAMA[v]:null,
  batasImplementasi:()=>[
   'Pengelola ini merupakan model perangkat lunak; entry exception CPU dan pembentukan trap frame belum diimplementasikan dalam assembly.',
   'Callback karantina dan pengakhiran proses harus dihubungkan ke scheduler/process manager native sebelum dapat menghentikan proses sungguhan.',
   'Page Fault menggunakan callback Phase 15; belum ada pemulihan MMU, pembacaan CR2 native, atau IRETQ.',
   'Kernel panic hanya mengubah status dan memanggil callback; belum ada panic screen, stack trace native, watchdog, atau reboot perangkat.'
  ]
 };
}
export const INFORMASI_EXCEPTION=Object.freeze(NAMA.map((nama,vector)=>({vector,nama,membawaErrorCode:ERROR_CODE.has(vector)})));
