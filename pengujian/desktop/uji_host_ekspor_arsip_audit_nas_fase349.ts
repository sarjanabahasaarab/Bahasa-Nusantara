import assert from 'node:assert/strict';
import { mkdtemp, chmod, mkdir, rm, readFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { dekripsiArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';

async function utama() {
 if (process.platform !== 'linux' && process.platform !== 'darwin') { console.log('Fase 349: uji host ekspor dilewati pada platform non-POSIX.'); return; }
 const root=await mkdtemp(join(tmpdir(),'nusantara-host-export-v349-')); await chmod(root,0o700);
 try {
  const exportDir=join(root,'export'); await mkdir(exportDir,{mode:0o700});
  let izin=true, batalkan=false;
  const mesin: MesinPaketHostNAS={
   async pilihPaketNAS(){return '/staging/demo.nas';},
   async periksaPaketNAS(){return {idAplikasi:'demo.app',nama:'Demo',versi:'1.0.0',penerbit:'uji',ditandatangani:true,penerbitTepercaya:true,targetKompatibel:true,ukuranByte:100,izin:[],dapatDipasang:true,alasan:[]};},
   async pasangPaketNAS(){return {sukses:true,pesan:'OK'};},
   async daftarAplikasiNAS(){return [];},
   async hapusPaketNAS(){return {sukses:true,pesan:'OK'};},
  };
  const host=buatHostPaketNAS({
   pilihBerkasNative:async()=>'/staging/demo.nas',otorisasiAdministrator:async()=>true,
   otorisasiBacaAudit:async()=>izin,otorisasiKelolaAudit:async()=>izin,
   catatAuditPersisten:async()=>undefined,direktoriAplikasi:join(root,'apps'),
   lokasiTrustStore:join(root,'trust.json'),lokasiJurnalAudit:join(root,'jurnal','nas.jsonl'),
   lokasiDirektoriArsipAudit:join(root,'arsip'),targetHost:'pc-x86_64',mesinUji:mesin,
   pilihLokasiEksporAuditNative:async nama=>batalkan?null:join(exportDir,nama),
   ambilKunciEnkripsiArsipAudit: async (idKunci) => ({ id: idKunci ?? 'uji-v1', kunci: Buffer.alloc(32, 7) }),
      periksaLingkunganNative:async()=>({direktoriTerlindungi:true,trustStoreTerlindungi:true,auditPersisten:true}),
  });
  await host.nas.pratinjauPemasangan();
  const rotasi=await host.nas.rotasiAudit() as {berhasil:boolean;namaArsip:string};
  assert.equal(rotasi.berhasil,true);
  const ekspor=await host.nas.eksporArsipAudit({nama:rotasi.namaArsip}) as {berhasil:boolean;sha256:string};
  assert.equal(ekspor.berhasil,true,'Host harus mengekspor arsip yang lolos verifikasi.');
  const file=await readFile(join(exportDir,rotasi.namaArsip),'utf8');
  const plainExport = dekripsiArsipAuditNAS(file, { id: 'uji-v1', kunci: Buffer.alloc(32, 7) });
  assert.ok(plainExport.includes(ekspor.sha256),'Ciphertext ekspor harus dapat dibuka dengan kunci host dan berisi hash yang cocok.');
  const existsBefore=await readFile(join(exportDir,rotasi.namaArsip),'utf8');
  const duplicate=await host.nas.eksporArsipAudit({nama:rotasi.namaArsip}) as {berhasil:boolean};
  assert.equal(duplicate.berhasil,false,'Ekspor tidak boleh menimpa file yang sudah ada.');
  assert.equal(await readFile(join(exportDir,rotasi.namaArsip),'utf8'),existsBefore);
  batalkan=true;
  const cancelled=await host.nas.eksporArsipAudit({nama:rotasi.namaArsip}) as {berhasil:boolean;dibatalkan:boolean};
  assert.equal(cancelled.berhasil,false); assert.equal(cancelled.dibatalkan,true);
  izin=false;
  const denied=await host.nas.eksporArsipAudit({nama:rotasi.namaArsip}) as {berhasil:boolean};
  assert.equal(denied.berhasil,false,'Ekspor wajib ditolak tanpa otorisasi.');
  console.log('Fase 349: 7 pemeriksaan integrasi ekspor host lulus.');
 } finally { await rm(root,{recursive:true,force:true}); }
}
void utama();
