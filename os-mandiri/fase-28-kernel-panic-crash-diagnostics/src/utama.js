import {buatPengelolaPanicKernel} from './panic-manager.js';
const saved=[];
const manager=buatPengelolaPanicKernel({
 versiOS:'NUSANTARA-OS-0.28.0',
 simpanLaporan:async ({id,laporan})=>{saved.push({id,laporan});return {lokasi:'/sistem/crash/'+id+'.json'};},
 tampilkanLayar:async ({teks})=>{if(!teks.includes('KERNEL PANIC'))throw Error('Layar panic tidak valid.');return true;}
});
const result=await manager.tangani({
 mode:'KERNEL',penyebab:'Invalid Opcode',
 exception:{vector:6,nama:'Invalid Opcode (#UD)',mode:'KERNEL',errorCode:0n,
 frame:{cs:8,rip:0xffffffff80001000n,rsp:0xffffffff80008000n,rflags:2n,registers:{rax:0n,rbx:1n}}},
 diagnostik:['Exception diterima dari IDT Phase 26','Kernel Exception Manager Phase 27 memicu panic.']
});
if(!result.valid||result.status!=='KERNEL_PANIC'||result.penyimpanan.valid!==true)throw new Error('Demo kernel panic gagal.');
const blocked=await manager.mintaPemulihan({id:result.report.id});
if(blocked.status!=='DITOLAK')throw new Error('Restart otomatis seharusnya ditolak.');
if(!manager.verifikasi().valid)throw new Error('Verifikasi laporan gagal.');
console.log(JSON.stringify({status:'VALID',fase:28,jenis:result.status,laporan:result.report.id,tersimpan:saved.length,restartDefault:blocked.status,integritas:result.report.integritas.algoritma}));
