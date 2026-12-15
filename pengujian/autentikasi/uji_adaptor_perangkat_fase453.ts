/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 453 — integrasi autentikasi pusat dan sesi perangkat.
 */
import assert from 'node:assert/strict';
import { buatAdaptorSesiAutentikasiPerangkat } from '../../src/autentikasi/adaptorPerangkat';
import { PengelolaSesi } from '../../src/autentikasi/sesi';

let sql='', parameter: unknown[]=[];
const db:any={
  eksekusi:(q:string,p:unknown[])=>{sql=q;parameter=p;return {barisTerpengaruh:1,sukses:true};},
};
const pengelolaSesi=new PengelolaSesi(db);
const autentikasi:any={
  pengelolaSesi,
  validasiPermintaan:(req:any)=>req.valid
    ? {pengguna:{id:42},sesi:{id:'a'.repeat(32)},tokenSesi:'token-rahasia'}
    : null,
};
const adaptor=buatAdaptorSesiAutentikasiPerangkat(autentikasi);
const req:any={valid:true};
const identitas=await adaptor.ambilSesiTerverifikasi(req);
assert.deepEqual(identitas,{idPengguna:'42',idSesi:'a'.repeat(32)});
assert.equal(await adaptor.ambilSesiTerverifikasi({valid:false} as any),null);
await adaptor.cabutSesi('a'.repeat(32));
assert.match(sql,/DELETE FROM sesi WHERE id = \?/);
assert.deepEqual(parameter,['a'.repeat(32)]);
await assert.rejects(()=>adaptor.cabutSesi('token-klien'),/ID sesi/);
console.log('Fase 453: 4 pemeriksaan integrasi lulus.');
