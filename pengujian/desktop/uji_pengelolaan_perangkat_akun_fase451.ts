/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 451 — klien daftar dan pencabutan perangkat.
 */
import assert from 'node:assert/strict';
import { LayananPerangkatAkun, type TransportPerangkat } from '../../src/desktop/settings/layanan-perangkat-akun';

const perangkat = { idPerangkat:'phone-a', namaPerangkat:'Ponsel utama', platform:'android', versiAplikasi:'1.0', dibuatPada:1000, terakhirAktifPada:2000, kedaluwarsaPada:3000, perangkatSaatIni:false };
let jumlah=0;
async function uji(nama:string,fn:()=>Promise<void>){await fn();jumlah++;console.log('[LULUS] '+nama);}
const response=(body:unknown,status=200)=>new Response(JSON.stringify(body),{status,headers:{'Content-Type':'application/json'}});
await uji('daftar perangkat memvalidasi metadata dan tidak memerlukan token CSRF',async()=>{
  const transport:TransportPerangkat=async(_url,init)=>{assert.equal(init.method,'GET');assert.equal(init.credentials,'same-origin');return response({sukses:true,perangkat:[perangkat,{...perangkat,idPerangkat:'invalid',platform:'alien'}]});};
  const hasil=await new LayananPerangkatAkun(transport,()=>null).daftar();
  assert.equal(hasil.sukses,true);assert.equal(hasil.perangkat.length,1);assert.equal(hasil.perangkat[0].namaPerangkat,'Ponsel utama');
});
await uji('mutasi ditolak lokal jika token CSRF tidak tersedia',async()=>{
  let dipanggil=false;const transport:TransportPerangkat=async()=>{dipanggil=true;return response({sukses:true});};
  const hasil=await new LayananPerangkatAkun(transport,()=>null).cabut('phone-a');
  assert.equal(hasil.sukses,false);assert.equal(dipanggil,false);assert.match(hasil.pesan||'',/CSRF/);
});
await uji('pencabutan perangkat mengirim token CSRF dan kredensial same-origin',async()=>{
  let url='',init:RequestInit={};const transport:TransportPerangkat=async(u,i)=>{url=u;init=i;return response({sukses:true,dicabut:1,gagal:0});};
  const hasil=await new LayananPerangkatAkun(transport,()=> 'token-uji').cabut('phone/a');
  assert.equal(url,'/api/akun/keamanan/perangkat/phone%2Fa');assert.equal(init.method,'DELETE');assert.equal(init.credentials,'same-origin');
  assert.equal((init.headers as Record<string,string>)['X-CSRF-Token'],'token-uji');assert.equal(hasil.sukses,true);
});
await uji('pencabutan semua perangkat lain menggunakan endpoint khusus',async()=>{
  let url='';const transport:TransportPerangkat=async(u)=>{url=u;return response({sukses:true,dicabut:2,gagal:0,sesiSaatIniDipertahankan:true});};
  const hasil=await new LayananPerangkatAkun(transport,()=> 'token-uji').cabutLainnya();
  assert.equal(url,'/api/akun/keamanan/perangkat/cabut-lainnya');assert.equal(hasil.sukses,true);assert.equal(hasil.dicabut,2);
});
await uji('server 503 tidak pernah dilaporkan sebagai sukses',async()=>{
  const hasil=await new LayananPerangkatAkun(async()=>response({sukses:false,pesan:'Tidak tersedia'},503),()=> 'token-uji').cabutLainnya();
  assert.equal(hasil.sukses,false);assert.match(hasil.pesan||'',/Tidak tersedia/);
});
console.log(`Fase 451: ${jumlah}/5 pengujian lulus.`);
