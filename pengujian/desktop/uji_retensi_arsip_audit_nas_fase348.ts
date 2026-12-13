import assert from 'node:assert/strict';
import { mkdtemp, chmod, rm, access } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatPenyimpananArsipAuditNASNode } from '../../src/host/paket/audit-paket-nas-archive-node';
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
assert.throws(()=>rencanakanRetensiAuditNAS([{...arsip[0],ukuranByte:-1}],{maksJumlahArsip:1,maksTotalByte:100}),/Metadata/);
if (process.platform === 'linux' || process.platform === 'darwin') {
 const root=await mkdtemp(join(tmpdir(),'nusantara-retention-v348-'));
 await chmod(root,0o700);
 try {
  const store=buatPenyimpananArsipAuditNASNode(join(root,'arsip'));
  const n=nama('d');
  await store.simpanArsipAtomik(n,'{"uji":true}');
  await store.hapusArsip(n);
  await assert.rejects(()=>access(join(root,'arsip',n)));
 } finally { await rm(root,{recursive:true,force:true}); }
} else {
 console.log('Fase 348: uji filesystem dilewati pada platform non-POSIX.');
}
console.log('Fase 348: 7 pemeriksaan retensi dan penghapusan arsip lulus.');
