import {strict as assert} from 'node:assert';
import {normalisasiDaftarAplikasiBawaan,daftarAplikasiBawaan,aturAsosiasiAplikasiBawaan} from '../../src/desktop/settings/layanan-aplikasi-bawaan';
async function jalankan(){
 const g=globalThis as typeof globalThis&{window?:unknown};const lama=g.window;
 try{
  const baik=[{id:'nusantara.editor',nama:'Editor NUSANTARA',jenisDidukung:['teks','nusantara'],versi:'1.0'}];
  assert.equal(normalisasiDaftarAplikasiBawaan(baik,'teks')?.length,1);
  assert.equal(normalisasiDaftarAplikasiBawaan(baik,'gambar')?.length,0);
  assert.equal(normalisasiDaftarAplikasiBawaan([{...baik[0],id:'../editor'}],'teks'),null);
  assert.equal(normalisasiDaftarAplikasiBawaan([{...baik[0]},{...baik[0]}],'teks'),null);
  g.window={} as never;
  assert.equal((await daftarAplikasiBawaan('teks')).tersedia,false);
  assert.equal((await aturAsosiasiAplikasiBawaan('teks','nusantara.editor')).berhasil,false);
  let jenisDipanggil='';let asosiasi='';
  g.window={nusantaraNative:{versiApi:1,aplikasiBawaan:{
   daftarAplikasiTersedia:async(jenis:string)=>{jenisDipanggil=jenis;return baik;},
   bacaAsosiasi:async()=>[],
   aturAsosiasi:async(x:{jenis:string;idAplikasi:string})=>{asosiasi=x.jenis+':'+x.idAplikasi;return{berhasil:true};}
  }}} as never;
  const hasil=await daftarAplikasiBawaan('teks');
  assert.equal(hasil.tersedia,true);assert.equal(hasil.aplikasi[0].id,'nusantara.editor');assert.equal(jenisDipanggil,'teks');
  assert.equal((await aturAsosiasiAplikasiBawaan('teks','nusantara.editor')).berhasil,true);
  assert.equal(asosiasi,'teks:nusantara.editor');
  assert.equal((await aturAsosiasiAplikasiBawaan('gambar','nusantara.editor')).berhasil,false);
  assert.equal((await aturAsosiasiAplikasiBawaan('teks','aplikasi.tidak.ada')).berhasil,false);
  console.log('Fase 513 — pemilih aplikasi native: LULUS (11 pemeriksaan).');
 }finally{if(lama===undefined)Reflect.deleteProperty(g,'window');else g.window=lama;}
}
void jalankan();
