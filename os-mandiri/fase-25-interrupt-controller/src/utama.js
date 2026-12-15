import {buatPengendaliInterupsi,buatBackendInterruptSimulasi} from './interrupt-controller.js';
const madt={localApicAlamat:0xfee00000n,entri:[
 {jenis:'LOCAL_APIC',processorId:0,apicId:0,enabled:true},
 {jenis:'IO_APIC',ioApicId:1,alamat:0xfec00000n,gsiBase:0},
 {jenis:'INTERRUPT_SOURCE_OVERRIDE',bus:0,source:1,gsi:9,flags:0x000f}
]};
const backend=buatBackendInterruptSimulasi(),ctl=buatPengendaliInterupsi({backend});
const topology=ctl.inisialisasi(madt),enabled=topology.valid?await ctl.aktifkan():topology;
const route=enabled.valid?await ctl.daftarkanRute({id:'keyboard',irq:1}):enabled;
let dispatch=null;
if(route.valid){ctl.daftarkanHandler(route.rute.vector,async()=>({diterima:true}));await ctl.bukaMask('keyboard');dispatch=await ctl.dispatch(route.rute.vector,{sumber:'demo'});}
const valid=topology.valid&&enabled.valid&&route.valid&&dispatch?.valid&&ctl.verifikasi().valid;
console.log(JSON.stringify({produk:'NUSANTARA OS',fase:25,status:valid?'VALID':'TIDAK_VALID',topologi:topology.valid?{jumlahLocalApic:topology.topologi.localApic.length,jumlahIoApic:topology.topologi.ioApic.length}:topology.errors,rute:route.valid?{id:route.rute.id,irq:route.rute.irq,gsi:route.rute.gsi,vector:route.rute.vector}:route.errors,dispatch:dispatch?.valid??false,operasiBackend:backend.operasi.map(x=>x.jenis),catatan:'Seluruh akses APIC dan EOI menggunakan backend simulasi; belum menjalankan interupsi fisik.'},null,2));
if(!valid)process.exitCode=1;
