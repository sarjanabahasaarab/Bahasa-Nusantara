import {strict as assert} from 'node:assert';
import {normalisasiAsosiasiBawaan,normalisasiDaftarAplikasiBawaan,daftarAplikasiBawaan,bacaAsosiasiAplikasiBawaan,aturAsosiasiAplikasiBawaan} from '../../src/desktop/settings/layanan-aplikasi-bawaan';
async function jalankan(){
 const g=globalThis as typeof globalThis&{window?:unknown};const lama=g.window;
 try{
  assert.equal(normalisasiAsosiasiBawaan([{jenis:'gambar',idAplikasi:'nusantara.galeri',namaAplikasi:'Galeri',tersedia:true}])?.length,1);
  assert.equal(normalisasiAsosiasiBawaan([{jenis:'root',idAplikasi:'app',namaAplikasi:'Aplikasi',tersedia:true}]),null);
  assert.deepEqual(normalisasiDaftarAplikasiBawaan([{id:'app.galeri',nama:'  Galeri  ',jenisDidukung:['gambar'],versi:' 1.0 '}],'gambar'),[{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar'],versi:'1.0'}]);
  assert.equal(normalisasiDaftarAplikasiBawaan([{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar','gambar']}],'gambar'),null);
  assert.equal(normalisasiDaftarAplikasiBawaan([{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar'],versi:'   '}],'gambar'),null);
  assert.equal(normalisasiDaftarAplikasiBawaan([{id:'app.galeri',nama:'Galeri',jenisDidukung:['audio']}],'gambar'),null);
  assert.equal(normalisasiAsosiasiBawaan([{jenis:'gambar',idAplikasi:'app.a',namaAplikasi:'A',tersedia:true},{jenis:'gambar',idAplikasi:'app.b',namaAplikasi:'B',tersedia:true}]),null);
  g.window={} as never;assert.equal((await bacaAsosiasiAplikasiBawaan()).tersedia,false);
  assert.equal((await aturAsosiasiAplikasiBawaan('gambar','app.galeri')).berhasil,false);
  let panggil=0;
  g.window={nusantaraNative:{versiApi:1,aplikasiBawaan:{
   daftarAplikasiTersedia:async(jenis:string)=>jenis==='gambar'?[{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar']}]:[],
   bacaAsosiasi:async()=>[{jenis:'gambar',idAplikasi:'app.galeri',namaAplikasi:'Galeri',tersedia:true}],
   aturAsosiasi:async(input:unknown)=>{panggil++;assert.deepEqual(input,{jenis:'gambar',idAplikasi:'app.galeri'});return{berhasil:true,pesan:'Asosiasi tersimpan'};}
  }}} as never;
  assert.equal((await bacaAsosiasiAplikasiBawaan()).entri[0].namaAplikasi,'Galeri');
  assert.equal((await aturAsosiasiAplikasiBawaan('gambar','app.galeri')).berhasil,true);
  assert.equal(panggil,1);
  assert.equal((await daftarAplikasiBawaan('gambar',0)).tersedia,false);
  g.window={nusantaraNative:{versiApi:1,aplikasiBawaan:{bacaAsosiasi:async()=>[],aturAsosiasi:async()=>({berhasil:true}),daftarAplikasiTersedia:()=>new Promise(()=>{})}}} as never;
  const katalogMacet=await daftarAplikasiBawaan('gambar',1);
  assert.equal(katalogMacet.tersedia,false);
  assert.match(katalogMacet.pesan,/terlalu lama/);
  assert.equal((await aturAsosiasiAplikasiBawaan('root','app.galeri')).berhasil,false);
  assert.equal((await bacaAsosiasiAplikasiBawaan(0)).tersedia,false);
  assert.equal((await aturAsosiasiAplikasiBawaan('gambar','app.galeri',0)).berhasil,false);
  g.window={nusantaraNative:{versiApi:1,aplikasiBawaan:{
   bacaAsosiasi:()=>new Promise(()=>{}),aturAsosiasi:async()=>({berhasil:true}),daftarAplikasiTersedia:async()=>[{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar']}]
  }}} as never;
  const asosiasiMacet=await bacaAsosiasiAplikasiBawaan(1);
  assert.equal(asosiasiMacet.tersedia,false);
  assert.match(asosiasiMacet.pesan,/terlalu lama membaca asosiasi/);
  g.window={nusantaraNative:{versiApi:1,aplikasiBawaan:{
   bacaAsosiasi:async()=>[],aturAsosiasi:()=>new Promise(()=>{}),daftarAplikasiTersedia:async()=>[{id:'app.galeri',nama:'Galeri',jenisDidukung:['gambar']}]
  }}} as never;
  const perubahanMacet=await aturAsosiasiAplikasiBawaan('gambar','app.galeri',1);
  assert.equal(perubahanMacet.berhasil,false);
  assert.match(perubahanMacet.pesan,/terlalu lama/);
 }finally{if(lama===undefined)Reflect.deleteProperty(g,'window');else g.window=lama;}
 console.log('Fase 511 — aplikasi bawaan dan asosiasi berkas: LULUS (10 kelompok skenario).');
}
void jalankan();
