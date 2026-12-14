/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 466. */
import assert from 'node:assert/strict';
import { BusRuangRealtimeRedis } from '../../src/realtime/websocket/websocketRedisRoomBus';

let callback: ((isi:string,saluran:string)=>void)|undefined;
let saluranAktif='';
let dilepas=0;
const terbitan:{saluran:string;isi:string}[]=[];
let watermark=8;
const bus=new BusRuangRealtimeRedis({
 penerbit:{publish:async(saluran,isi)=>{terbitan.push({saluran,isi});return 1;}},
 pelanggan:{
  subscribe:async(saluran,penangan)=>{saluranAktif=saluran;callback=penangan;},
  unsubscribe:async(saluran)=>{assert.equal(saluran,saluranAktif);dilepas++;},
 },
 ambilUrutanTerbaru:async()=>watermark,
});
const pesan={id:'m-9',ruang:'ruang:umum',urutan:9,dibuatPada:900,muatan:{teks:'halo lintas node'}};
assert.equal(await bus.terbitkan(pesan),1);
assert.equal(terbitan.length,1);
assert.ok(terbitan[0].saluran.includes('nusantara:realtime:ruang:v1:'));
assert.equal(JSON.parse(terbitan[0].isi).pesan.id,'m-9');
const diterima:unknown[]=[];
const sub=await bus.langgani({ruang:'ruang:umum',terima:p=>diterima.push(p)});
assert.equal(sub.urutanBatas,8);
callback?.(JSON.stringify({versi:1,jenis:'pesan-ruang',pesan}),saluranAktif);
assert.equal(diterima.length,1);
callback?.(JSON.stringify({versi:1,jenis:'pesan-ruang',pesan:{...pesan,ruang:'ruang:rahasia'}}),saluranAktif);
assert.equal(diterima.length,1);
callback?.('bukan-json',saluranAktif);
assert.equal(diterima.length,1);
await sub.tutup();
await sub.tutup();
assert.equal(dilepas,1);
await assert.rejects(()=>bus.terbitkan({...pesan,urutan:0}),/Envelope/);
await assert.rejects(()=>bus.terbitkan({...pesan,id:''}),/Envelope/);
await assert.rejects(()=>bus.langgani({ruang:'',terima:()=>{}}),/Nama ruang/);
await assert.rejects(()=>bus.langgani({ruang:' ruang:umum ',terima:()=>{}}),/Nama ruang/);
watermark=-1;
await assert.rejects(()=>bus.langgani({ruang:'ruang:umum',terima:()=>{}}),/Watermark/);
assert.equal(dilepas,2);
assert.throws(()=>new BusRuangRealtimeRedis({penerbit:{} as any,pelanggan:{} as any,ambilUrutanTerbaru:async()=>0}),/wajib tersedia/);
console.log('Fase 466: 12 pemeriksaan adaptor Redis Pub/Sub lintas-node selesai.');
