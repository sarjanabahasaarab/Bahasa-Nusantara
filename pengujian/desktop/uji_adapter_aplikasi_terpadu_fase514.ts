import {strict as assert} from 'node:assert';
import {normalisasiAdapterAplikasi,bacaAdapterAplikasiTerpadu} from '../../src/desktop/settings/layanan-adapter-aplikasi-terpadu';
async function jalankan(){
 const baik=[{id:'linux.apt',platform:'linux',format:'deb',tersedia:true,operasi:['inventaris','pasang','hapus'],keterangan:'Adapter paket Debian terdeteksi.'}];
 assert.equal(normalisasiAdapterAplikasi(baik)?.length,1);
 assert.equal(normalisasiAdapterAplikasi([{...baik[0],id:'../apt'}]),null);
 assert.equal(normalisasiAdapterAplikasi([{...baik[0]},{...baik[0]}]),null);
 assert.equal(normalisasiAdapterAplikasi([{...baik[0],format:'exe'}]),null);
 assert.equal(normalisasiAdapterAplikasi([{...baik[0],tersedia:false}]),null);
 assert.equal(normalisasiAdapterAplikasi([{...baik[0],operasi:['pasang','pasang']}]),null);
 const g=globalThis as typeof globalThis&{window?:unknown};const lama=g.window;
 try{
  g.window={} as never;assert.equal((await bacaAdapterAplikasiTerpadu()).tersedia,false);
  g.window={nusantaraNative:{versiApi:1,pengelolaAplikasi:{bacaAdapterTersedia:async()=>({berhasil:true,adapter:baik})}}} as never;
  const hasil=await bacaAdapterAplikasiTerpadu();assert.equal(hasil.tersedia,true);assert.equal(hasil.adapter[0].format,'deb');
  g.window={nusantaraNative:{versiApi:1,pengelolaAplikasi:{bacaAdapterTersedia:async()=>({berhasil:true,adapter:[{...baik[0],operasi:['hapus','hapus']}]})}}} as never;
  assert.equal((await bacaAdapterAplikasiTerpadu()).tersedia,false);
  g.window={nusantaraNative:{versiApi:1,pengelolaAplikasi:{bacaAdapterTersedia:async()=>{throw new Error('internal')}}}} as never;
  assert.equal((await bacaAdapterAplikasiTerpadu()).tersedia,false);
 }finally{if(lama===undefined)Reflect.deleteProperty(g,'window');else g.window=lama;}
 console.log('Fase 514 — adapter aplikasi terpadu: LULUS (10 pemeriksaan).');
}
void jalankan();
