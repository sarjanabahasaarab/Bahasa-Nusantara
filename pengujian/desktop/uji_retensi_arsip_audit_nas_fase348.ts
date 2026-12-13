import assert from 'node:assert/strict';
import { rencanakanRetensiAuditNAS } from '../../src/host/paket/audit-paket-nas-retention';

const nama=(n:string)=>'audit-'+n.repeat(24)+'.nas-archive.json';
const arsip=[
 {nama:nama('a'),ukuranByte:40,dibuatPada:'2026-01-01T00:00:00.000Z'},
 {nama:nama('b'),ukuranByte:30,dibuatPada:'2026-01-02T00:00:00.000Z'},
 {nama:nama('c'),ukuranByte:20,dibuatPada:'2026-01-03T00:00:00.000Z'},
];
const r=rencanakanRetensiAuditNAS(arsip,{maksJumlahArsip:2,maksTotalByte:60});
assert.deepEqual(r.hapus,[nama('a')],'Arsip tertua dipangkas lebih dahulu.');
assert.equal(r.jumlahSesudah,2);
assert.equal(r.byteSesudah,50);
const keepNewest=rencanakanRetensiAuditNAS(arsip.slice(2),{maksJumlahArsip:1,maksTotalByte:20});
assert.deepEqual(keepNewest.hapus,[]);
assert.throws(()=>rencanakanRetensiAuditNAS(arsip.slice(2),{maksJumlahArsip:1,maksTotalByte:10}),/terbaru sendiri/);
assert.throws(()=>rencanakanRetensiAuditNAS(arsip,{maksJumlahArsip:0,maksTotalByte:100}),/batas aman/);
assert.throws(()=>rencanakanRetensiAuditNAS([{...arsip[0],ukuranByte:-1}],{maksJumlahArsip:1,maksTotalByte:100}),/metadata/);
console.log('Fase 348: 6 pemeriksaan perencana retensi lulus.');
