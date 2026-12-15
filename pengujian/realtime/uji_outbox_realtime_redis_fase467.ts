/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 467. */
import assert from 'node:assert/strict';
import { RelayOutboxRealtimeRedis } from '../../src/realtime/websocket/websocketRedisOutboxRelay';
const calls:string[][]=[];let publishGagal=false;
const pesan={id:'m-10',ruang:'ruang:umum',urutan:10,dibuatPada:1000,muatan:{teks:'outbox'}};
const relay=new RelayOutboxRealtimeRedis({
 jalankanRedis:async args=>{
  calls.push([...args]);
  if(args[0]==='XAUTOCLAIM')return ['0-0',[],[]];
  if(args[0]==='XREADGROUP')return [['nusantara:realtime:replay:{global}:outbox',[['1-0',['pesan',JSON.stringify(pesan)]]]]];
  return 'OK';
 },
 bus:{terbitkan:async p=>{if(publishGagal)throw new Error('redis publish down');assert.equal(p.id,'m-10');return 1;}},
 konsumen:'node-a',ruang:'ruang:umum',batch:10,
});
await relay.siapkan();
assert.ok(calls.some(c=>c[0]==='XGROUP'&&c.includes('MKSTREAM')));
let hasil=await relay.prosesBatch();
assert.deepEqual(hasil,{diambil:1,terbit:1,gagal:0});
assert.ok(calls.some(c=>c[0]==='XACK'));
publishGagal=true;
hasil=await relay.prosesBatch();
assert.deepEqual(hasil,{diambil:1,terbit:0,gagal:1});
const gagalAck=calls.filter(c=>c[0]==='XACK').length;
assert.equal(gagalAck,1,'pesan gagal publish tidak boleh di-ACK');
assert.throws(()=>new RelayOutboxRealtimeRedis({jalankanRedis:async()=>null,bus:{terbitkan:async()=>1},konsumen:'bad node',ruang:'ruang:umum'}),/konsumen/);
assert.throws(()=>new RelayOutboxRealtimeRedis({jalankanRedis:async()=>null,bus:{terbitkan:async()=>1},konsumen:'node-a',ruang:'ruang:umum',batch:0}),/Batch/);
console.log('Fase 467: 7 pemeriksaan outbox, ACK, retry, dan validasi selesai.');
