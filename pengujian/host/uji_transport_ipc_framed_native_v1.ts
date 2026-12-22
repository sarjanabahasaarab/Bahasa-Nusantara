import assert from 'node:assert/strict';
import {
  bacaFrameIPCNativeV1,
  enkodeFrameIPCNativeV1,
  GalatTransportIPCNativeV1,
  layaniKoneksiIPCNativeV1,
} from '../../src/host/transport-ipc-framed-native-v1';
import { buatDispatcherIPCNativeV1 } from '../../src/host/dispatcher-ipc-layanan-sistem-native-v1';

async function* potongan(data: Uint8Array, ukuran: number): AsyncGenerator<Uint8Array> {
  for (let i=0;i<data.length;i+=ukuran) yield data.slice(i,i+ukuran);
}
const a={tipe:'sistem:permintaan',versiProtokol:1,id:'frame-001',layanan:'jaringan',metode:'daftarPerangkat',argumen:[]};
const b={tipe:'sistem:permintaan',versiProtokol:1,id:'frame-002',layanan:'daya',metode:'baca',argumen:[]};
const gabung=new Uint8Array([...enkodeFrameIPCNativeV1(a),...enkodeFrameIPCNativeV1(b)]);
const hasil=[] as unknown[];
for await (const x of bacaFrameIPCNativeV1(potongan(gabung,3))) hasil.push(x);
assert.deepEqual(hasil,[a,b]);
assert.throws(()=>enkodeFrameIPCNativeV1(a,2),(e:unknown)=>e instanceof GalatTransportIPCNativeV1 && e.kode==='FRAME_TERLALU_BESAR');
await assert.rejects(async()=>{for await(const _ of bacaFrameIPCNativeV1(potongan(new Uint8Array([0,0,0,0]),2))){};},(e:unknown)=>e instanceof GalatTransportIPCNativeV1 && e.kode==='FRAME_KOSONG');
await assert.rejects(async()=>{for await(const _ of bacaFrameIPCNativeV1(potongan(new Uint8Array([0,0,0,4,123]),2))){};},(e:unknown)=>e instanceof GalatTransportIPCNativeV1 && e.kode==='FRAME_TIDAK_LENGKAP');
await assert.rejects(async()=>{for await(const _ of bacaFrameIPCNativeV1(potongan(new Uint8Array([0,0,0,1,255]),1))){};},(e:unknown)=>e instanceof GalatTransportIPCNativeV1 && e.kode==='UTF8_TIDAK_VALID');
await assert.rejects(async()=>{for await(const _ of bacaFrameIPCNativeV1(potongan(new Uint8Array([0,0,0,1,123]),1))){};},(e:unknown)=>e instanceof GalatTransportIPCNativeV1 && e.kode==='JSON_TIDAK_VALID');

const audit:string[]=[];
const dispatcher=buatDispatcherIPCNativeV1({
  bacaSesiTepercaya:async()=>({idSesi:'session-517',subjek:'uji'}),
  izinkan:async()=>true,
  eksekusi:async(req)=>({hasil:req.id}),
  tulisAudit:async(e)=>{audit.push(e.status);},
});
const masuk=new Uint8Array([...enkodeFrameIPCNativeV1(a),...enkodeFrameIPCNativeV1(b)]);
const keluar:Uint8Array[]=[];
let ditutup=0;
const statistik=await layaniKoneksiIPCNativeV1({
  masuk:(async function*(){yield masuk.slice(0,2);yield masuk.slice(2,11);yield masuk.slice(11);})(),
  kirim:async(x)=>{keluar.push(x);},
  tutup:()=>{ditutup++;},
},dispatcher);
// Stream memuat dua frame lengkap; statistik harus menghitung keduanya.
assert.equal(statistik.frameDiterima,2);
assert.equal(statistik.frameDikirim,2);
assert.equal(ditutup,1);
assert.deepEqual(audit,['dimulai','berhasil','dimulai','berhasil']);
const respons=[] as unknown[];
for await(const x of bacaFrameIPCNativeV1((async function*(){yield keluar[0];})())) respons.push(x);
assert.equal((respons[0] as any).berhasil,true);
console.log('Fase 517: frame parsial/ganda, batas ukuran, UTF-8/JSON rusak, dispatcher, dan penutupan kanal lulus.');
