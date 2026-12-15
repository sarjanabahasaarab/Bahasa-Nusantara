import { strict as assert } from 'node:assert';
import { normalisasiInventarisIzinAplikasi, bacaIzinAplikasi, aturIzinAplikasi } from '../../src/desktop/settings/layanan-izin-aplikasi';
async function jalankan() {
 const g = globalThis as typeof globalThis & { window?: unknown }; const lama = g.window;
 try {
  assert.equal(normalisasiInventarisIzinAplikasi([{idAplikasi:'app.editor',namaAplikasi:'Editor',izin:'kamera',diizinkan:true}])?.length,1);
  assert.equal(normalisasiInventarisIzinAplikasi([{idAplikasi:'app.editor',namaAplikasi:'Editor',izin:'akses-root',diizinkan:true}]),null);
  assert.equal(normalisasiInventarisIzinAplikasi([{idAplikasi:'app.editor',namaAplikasi:'Editor',izin:'kamera',diizinkan:true},{idAplikasi:'app.editor',namaAplikasi:'Editor',izin:'kamera',diizinkan:false}]),null);
  g.window = {} as never; assert.equal((await bacaIzinAplikasi()).tersedia,false);
  assert.equal((await aturIzinAplikasi('app.editor','kamera',true)).berhasil,false);
  let panggil = 0;
  g.window = {nusantaraNative:{versiApi:1,izinAplikasi:{
   bacaInventaris:async()=>[{idAplikasi:'app.editor',namaAplikasi:'Editor',izin:'kamera',diizinkan:false}],
   atur:async(input:unknown)=>{panggil++; assert.deepEqual(input,{idAplikasi:'app.editor',izin:'kamera',diizinkan:true}); return {berhasil:true,pesan:'Izin diperbarui'};}
  }}} as never;
  assert.equal((await bacaIzinAplikasi()).entri[0].diizinkan,false);
  assert.equal((await aturIzinAplikasi('app.editor','kamera',true)).berhasil,true);
  assert.equal(panggil,1);
  assert.equal((await aturIzinAplikasi('app.editor','akses-root',true)).berhasil,false);
 } finally { if(lama===undefined) Reflect.deleteProperty(g,'window'); else g.window=lama; }
 console.log('Fase 510 — manajemen izin aplikasi: LULUS (7 skenario).');
}
void jalankan();
