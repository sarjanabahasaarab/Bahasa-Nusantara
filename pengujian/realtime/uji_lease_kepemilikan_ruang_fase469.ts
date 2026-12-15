/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 469. */
import assert from 'node:assert/strict';
import { LeaseKepemilikanRuangRedis } from '../../src/realtime/websocket/websocketRoomOwnershipLeaseRedis';
let aktif:{pemilik:string;token:number}|null=null;let urutan=0;let kedaluwarsa=0;
const redis=async(args:readonly string[]):Promise<unknown>=>{
 const script=args[1];
 if(script.includes('ACQUIRE')){
  const pem=args[args.length-2],ttl=Number(args[args.length-1]);
  if(aktif&&aktif.pemilik!==pem)return [0,String(aktif.token)];
  if(!aktif)aktif={pemilik:pem,token:++urutan};
  kedaluwarsa=ttl;return [1,String(aktif.token),String(ttl)];
 }
 if(script.includes('RENEW')){const pemilik=args[args.length-3],token=args[args.length-2];if(!aktif||aktif.pemilik!==pemilik||String(aktif.token)!==token)return 0;kedaluwarsa=Number(args[args.length-1]);return 1;}
 if(script.includes('CHECK')){const pemilik=args[args.length-2],token=args[args.length-1];return aktif&&aktif.pemilik===pemilik&&String(aktif.token)===token?1:0;}
 if(script.includes('RELEASE')){const pemilik=args[args.length-2],token=args[args.length-1];if(!aktif||aktif.pemilik!==pemilik||String(aktif.token)!==token)return 0;aktif=null;return 1;}
 throw new Error('Skrip tidak dikenal');
};
const lease=new LeaseKepemilikanRuangRedis({jalankanRedis:redis,ttlMs:5000});
const a=await lease.ambil('ruang:berita','node-a');
assert.ok(a);assert.equal(a.fencingToken,1);
assert.equal(await lease.ambil('ruang:berita','node-b'),null,'node lain tidak boleh merebut lease aktif');
assert.equal(await lease.masihPemilik(a),true);
assert.equal(await lease.perbarui(a),true);
assert.equal(await lease.lepas({...a,fencingToken:99}),false,'token lama tidak boleh melepas lease baru');
assert.equal(await lease.lepas(a),true);
const b=await lease.ambil('ruang:berita','node-b');
assert.ok(b);assert.equal(b.fencingToken,2,'fencing token harus selalu naik');
assert.equal(await lease.masihPemilik(a),false,'pemilik lama harus kehilangan hak');
assert.equal(await lease.masihPemilik(b),true);
assert.equal(await lease.lepas(b),true);
assert.throws(()=>lease.ambil('ruang:berita','node yang tidak valid'),/pemilik/);
assert.throws(()=>new LeaseKepemilikanRuangRedis({jalankanRedis:redis,ttlMs:50}),/TTL/);
assert.ok(kedaluwarsa===5000);
console.log('Fase 469: 10 pemeriksaan lease, konkurensi, pembaruan, pelepasan, dan fencing token selesai.');
