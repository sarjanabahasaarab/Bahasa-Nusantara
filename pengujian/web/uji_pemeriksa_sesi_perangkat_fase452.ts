/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 452 — autentikasi sesi dan perlindungan CSRF API perangkat.
 */
import assert from 'node:assert/strict';
import { buatPemeriksaSesiPerangkat } from '../../src/web/pemeriksaSesiPerangkat';
import type { PermintaanWeb } from '../../src/web/jenis';

function permintaan(metode: string, headers: Record<string,string> = {}, cookies: Record<string,string> = {}): PermintaanWeb {
  return {
    id:'uji', metode:metode as any, jalur:'/api/akun/keamanan/perangkat', urlLengkap:'/api/akun/keamanan/perangkat',
    kueri:{}, parameter:{}, tajuk:Object.fromEntries(Object.entries(headers).map(([k,v])=>[k.toLowerCase(),v])),
    badan:null, kuki:cookies, ipKlien:'127.0.0.1',
    ambilKueri(k){return this.kueri[k]}, ambilParam(k){return this.parameter[k]},
    ambilTajuk(k){return this.tajuk[k.toLowerCase()]}, ambilKuki(k){return this.kuki[k]},
    badanJSON(){return null},
  } as PermintaanWeb;
}
const sesi={idPengguna:'pengguna-1',idSesi:'sesi-1'};
let panggilanResolver=0;
const periksa=buatPemeriksaSesiPerangkat({
  asalDiizinkan:['https://nusantara.example'],
  ambilSesiTerverifikasi:async()=>{panggilanResolver++;return sesi;},
});
let lulus=0;
async function uji(nama:string, fn:()=>Promise<void>){await fn();lulus++;console.log('[LULUS] '+nama);}
await uji('GET membutuhkan sesi tepercaya dan tidak membutuhkan CSRF',async()=>{
  assert.deepEqual(await periksa(permintaan('GET')),sesi);
});
await uji('mutasi menerima Origin tepat dan token cookie/header yang cocok',async()=>{
  assert.deepEqual(await periksa(permintaan('DELETE',{'origin':'https://nusantara.example','x-csrf-token':'token-aman'},{nusantara_csrf:'token-aman'})),sesi);
});
await uji('mutasi menolak Origin asing',async()=>{
  assert.equal(await periksa(permintaan('POST',{'origin':'https://asing.example','x-csrf-token':'token-aman'},{nusantara_csrf:'token-aman'})),null);
});
await uji('mutasi menolak token CSRF yang tidak cocok',async()=>{
  assert.equal(await periksa(permintaan('POST',{'origin':'https://nusantara.example','x-csrf-token':'salah'},{nusantara_csrf:'token-aman'})),null);
});
await uji('mutasi menolak token CSRF yang hilang',async()=>{
  assert.equal(await periksa(permintaan('POST',{'origin':'https://nusantara.example'})),null);
});
await uji('resolver sesi gagal tertutup ketika melempar galat',async()=>{
  const gagal=buatPemeriksaSesiPerangkat({asalDiizinkan:['https://nusantara.example'],ambilSesiTerverifikasi:async()=>{throw Error('offline');}});
  assert.equal(await gagal(permintaan('GET')),null);
});
await uji('identitas pengguna dari header tidak dapat mengganti sesi server',async()=>{
  const hasil=await periksa(permintaan('GET',{'x-user-id':'pengguna-palsu'}));
  assert.deepEqual(hasil,sesi);
});
assert.equal(panggilanResolver,7);
console.log(`Fase 452: ${lulus}/7 pengujian lulus.`);
