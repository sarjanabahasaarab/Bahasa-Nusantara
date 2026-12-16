import {buatIDT,pasangGateStandar,pasangHandlerExceptionStandar,buatKerangkaISR} from './idt-isr.js';
const operasi=[],backend={async lidt(d){operasi.push({instruksi:'LIDT',limit:d.limit,base:'0x'+d.base.toString(16)});return true;}};
const idt=buatIDT({backend}),gates=pasangGateStandar(idt),handlers=pasangHandlerExceptionStandar(idt);
const loaded=gates.valid&&handlers.valid?await idt.load():{valid:false};
const isr=buatKerangkaISR({idt}),exception=loaded.valid?isr.kirim(6,{errorCode:0n,registers:{rip:0xffff_ffff_8000_3000n}}):loaded;
const valid=gates.valid&&handlers.valid&&loaded.valid&&exception.valid&&idt.status().jumlahGate===256;
console.log(JSON.stringify({produk:'NUSANTARA OS',fase:26,status:valid?'VALID':'TIDAK_VALID',jumlahGate:idt.jumlahGate(),idtr:loaded.idtr?{limit:loaded.idtr.limit,base:'0x'+loaded.idtr.base.toString(16)}:null,exception:exception.valid?{vector:exception.frame.vector,nama:exception.frame.nama,ditangani:exception.ditangani}:exception.errors,backend:operasi,catatan:'LIDT disimulasikan melalui backend; belum mengeksekusi instruksi privileged atau ISR assembly native.'},null,2));
if(!valid)process.exitCode=1;
