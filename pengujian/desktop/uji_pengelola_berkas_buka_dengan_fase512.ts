import {strict as assert} from 'node:assert';
import {normalisasiDaftarBerkas,bacaDiretorioBerkas,bukaBerkasDenganNative} from '../../src/desktop/settings/layanan-pengelola-berkas';
async function jalankan(){
 const g=globalThis as typeof globalThis&{window?:unknown};const lama=g.window;
 try{
  assert.equal(normalisasiDaftarBerkas([{nama:'catatan.txt',jalur:'/Dokumen/catatan.txt',jenis:'berkas',ukuran:12}])?.length,1);
  assert.equal(normalisasiDaftarBerkas([{nama:'escape',jalur:'/Dokumen/../rahasia',jenis:'berkas'}]),null);
  assert.equal(normalisasiDaftarBerkas([{nama:'a',jalur:'/a',jenis:'berkas'},{nama:'b',jalur:'/a',jenis:'berkas'}]),null);
  g.window={} as never;assert.equal((await bacaDiretorioBerkas('/')).tersedia,false);
  assert.equal((await bukaBerkasDenganNative('/Dokumen/a.txt')).berhasil,false);
  let dibuka='';
  g.window={nusantaraNative:{versiApi:1,pengelolaBerkas:{
   bacaDirektori:async(jalur:string)=>{assert.equal(jalur,'/');return[{nama:'catatan.txt',jalur:'/catatan.txt',jenis:'berkas'}];},
   bukaDengan:async(jalur:string)=>{dibuka=jalur;return{berhasil:true,pesan:'Dibuka oleh aplikasi terkait'};}
  }}} as never;
  assert.equal((await bacaDiretorioBerkas('/')).berkas[0].nama,'catatan.txt');
  assert.equal((await bukaBerkasDenganNative('/catatan.txt')).berhasil,true);
  assert.equal(dibuka,'/catatan.txt');
  assert.equal((await bukaBerkasDenganNative('/../rahasia')).berhasil,false);
 }finally{if(lama===undefined)Reflect.deleteProperty(g,'window');else g.window=lama;}
 console.log('Fase 512 — Pengelola Berkas dan Buka dengan: LULUS (8 skenario).');
}
void jalankan();
