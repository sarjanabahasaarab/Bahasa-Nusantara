/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 463. */
import assert from 'node:assert/strict';
import { JurnalReplayPesanRealtimeRedis } from '../../src/realtime/websocket/websocketMessageReplayRedis';

const panggilan:string[][]=[];
let responsTambah={duplikat:false,pesan:{id:'m-1',ruang:'ruang:umum',urutan:1,dibuatPada:100,muatan:{teks:'halo'}}};
let responsReplay={ruang:'ruang:umum',urutanAwal:1,urutanAkhir:3,adaGap:false,pesan:[
 {id:'m-2',ruang:'ruang:umum',urutan:2,dibuatPada:200,muatan:{teks:'dua'}},
 {id:'m-3',ruang:'ruang:umum',urutan:3,dibuatPada:300,muatan:{teks:'tiga'}},
]};
const jurnal=new JurnalReplayPesanRealtimeRedis({
 jalankanRedis:async args=>{panggilan.push([...args]);return args[1].includes('REPLAY_APPEND')?JSON.stringify(responsTambah):JSON.stringify(responsReplay);},
 kapasitasPerRuang:50,ttlMs:60_000,
});
const pertama=await jurnal.tambah({ruang:'ruang:umum',id:'m-1',dibuatPada:100,muatan:{teks:'halo'}});
assert.equal(pertama.duplikat,false);
assert.equal(pertama.pesan.urutan,1);
assert.equal(panggilan[0][0],'EVAL');
assert.equal(panggilan[0][2],'3');
assert.ok(panggilan[0][5].endsWith(':outbox'),'outbox berada di hash-tag Redis Cluster yang sama');
assert.equal(panggilan[0][3].split('{')[1].split('}')[0],panggilan[0][4].split('{')[1].split('}')[0],'kunci memakai hash-tag Redis Cluster yang sama');
responsTambah={...responsTambah,duplikat:true};
assert.equal((await jurnal.tambah({ruang:'ruang:umum',id:'m-1',dibuatPada:100,muatan:{teks:'halo'}})).duplikat,true);
const replay=await jurnal.replay('ruang:umum',1,20);
assert.equal(replay.pesan.length,2);
assert.equal(replay.pesan[0].urutan,2);
assert.equal(replay.adaGap,false);
responsReplay={...responsReplay,urutanAwal:5,adaGap:true,pesan:[]};
assert.equal((await jurnal.replay('ruang:umum',1)).adaGap,true);
await assert.rejects(()=>jurnal.tambah({ruang:'',id:'x',dibuatPada:1,muatan:{}}),/Ruang tidak valid/);
await assert.rejects(()=>jurnal.tambah({ruang:'a',id:'x',dibuatPada:-1,muatan:{}}),/Waktu pesan tidak valid/);
await assert.rejects(()=>jurnal.replay('a',-1),/Urutan cursor tidak valid/);
await assert.rejects(()=>jurnal.replay('a',0,501),/Batas replay/);
await assert.rejects(()=>jurnal.tambah({ruang:'a',id:'x',dibuatPada:1,muatan:undefined}),/Muatan pesan/);
assert.throws(()=>new JurnalReplayPesanRealtimeRedis({jalankanRedis:async()=>null,kapasitasPerRuang:2}),/Kapasitas/);
console.log('Fase 463: 13 pemeriksaan jurnal replay pesan selesai.');
