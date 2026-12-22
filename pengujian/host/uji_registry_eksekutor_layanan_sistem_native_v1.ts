import assert from 'node:assert/strict';
import { buatRegistryEksekutorLayananNativeV1 } from '../../src/host/registry-eksekutor-layanan-sistem-native-v1';

const id='req-test-001';
const ctx={idPermintaan:id,idSesi:'session-123',subjek:'pengguna',alasan:'Mengaktifkan perangkat Wi-Fi',signal:new AbortController().signal};
const hasilOk = <T>(data: T) => ({ berhasil: true as const, data, idPermintaan: id });
let jumlahEksekusi=0;
const registry=buatRegistryEksekutorLayananNativeV1({layanan:{
  versiKontrak:1,
  jaringan:{
    kapabilitas:async()=>({tersedia:true,versiKontrak:1 as const,operasi:['daftarPerangkat','aturRadio']}),
    daftarPerangkat:async()=>{jumlahEksekusi++;return hasilOk([]);},
    bacaKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),
    aturRadio:async(device:string,aktif:boolean)=>{jumlahEksekusi++;return hasilOk({id:device,jenis:'wifi' as const,tersedia:true,aktif,terhubung:false});},
    aturKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),
  },
}});
const eksekusi=registry.eksekusi;
const req=(metode:string,argumen:unknown[]=[]):any=>({tipe:'sistem:permintaan',versiProtokol:1,id,layanan:'jaringan',metode,argumen});
assert.deepEqual(await eksekusi(req('daftarPerangkat'),ctx),hasilOk([]));
assert.equal(jumlahEksekusi,1);
assert.equal((await eksekusi(req('aturRadio',['wifi0',true]),ctx) as any).berhasil,true);
assert.equal(jumlahEksekusi,2);
assert.equal((await eksekusi(req('aturRadio',['wifi0','ya']),ctx) as any).kode,'INPUT_TIDAK_VALID');
assert.equal(jumlahEksekusi,2);
assert.equal((await eksekusi(req('aturRadio',['wifi0',true]),{...ctx,alasan:undefined}) as any).kode,'INPUT_TIDAK_VALID');
assert.equal(jumlahEksekusi,2);
assert.equal((await eksekusi({...req('hapusSemua'),metode:'hapusSemua'},ctx) as any).kode,'TIDAK_DIDUKUNG');
assert.equal((await eksekusi({...req('daftarPerangkat'),layanan:'paket'},ctx) as any).kode,'TIDAK_DIDUKUNG');
assert.equal((await eksekusi(req('daftarPerangkat'),{...ctx,signal:(()=>{const c=new AbortController();c.abort();return c.signal;})()}) as any).kode,'GAGAL');
const registryGagal=buatRegistryEksekutorLayananNativeV1({layanan:{versiKontrak:1,jaringan:{
  kapabilitas:async()=>({tersedia:true,versiKontrak:1 as const,operasi:['daftarPerangkat']}),
  daftarPerangkat:async()=>({berhasil:false as const,kode:'GAGAL' as const,pesan:'perangkat gagal',idPermintaan:id}),
  bacaKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),aturRadio:async()=>hasilOk({id:'wifi0',jenis:'wifi' as const,tersedia:true,aktif:false,terhubung:false}),aturKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),
}}});
await assert.rejects(()=>registryGagal.eksekusi(req('daftarPerangkat'),ctx),/SERVICE_OPERATION_FAILED/);
const registryTidakTersedia=buatRegistryEksekutorLayananNativeV1({layanan:{versiKontrak:1,jaringan:{
  kapabilitas:async()=>({tersedia:false,versiKontrak:1 as const,operasi:[],alasan:'Belum ada driver'}),
  daftarPerangkat:async()=>hasilOk([]),bacaKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),aturRadio:async(device:string,aktif:boolean)=>hasilOk({id:device,jenis:'wifi' as const,tersedia:true,aktif,terhubung:false}),aturKonfigurasi:async()=>hasilOk({modeAlamat:'otomatis' as const}),
}}});
assert.equal(((await registryTidakTersedia.eksekusi(req('kapabilitas'),ctx) as any).data.tersedia),false);
assert.equal((await registryTidakTersedia.eksekusi(req('daftarPerangkat'),ctx) as any).kode,'TIDAK_DIDUKUNG');
const registryKosong=buatRegistryEksekutorLayananNativeV1({layanan:{versiKontrak:1}});
assert.equal((await registryKosong.eksekusi(req('daftarPerangkat'),ctx) as any).kode,'TIDAK_DIDUKUNG');
console.log('Fase 516: registry allowlist, kapabilitas, validasi argumen, mutasi, dan fail-closed lulus.');
