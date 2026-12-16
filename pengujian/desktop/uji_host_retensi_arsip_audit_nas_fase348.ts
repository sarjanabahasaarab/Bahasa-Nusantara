import assert from 'node:assert/strict';
import { mkdtemp, chmod, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';

async function utama() {
 if (process.platform !== 'linux' && process.platform !== 'darwin') { console.log('Fase 348: host retention dilewati pada platform non-POSIX.'); return; }
 const root=await mkdtemp(join(tmpdir(),'nusantara-host-retention-v348-')); await chmod(root,0o700);
 try {
  let izin=true;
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
   kebijakanRetensiAudit:{maksJumlahArsip:1,maksTotalByte:8*1024*1024},
   ambilKunciEnkripsiArsipAudit: async (idKunci) => ({ id: idKunci ?? 'uji-v1', kunci: Buffer.alloc(32, 7) }),
      periksaLingkunganNative:async()=>({direktoriTerlindungi:true,trustStoreTerlindungi:true,auditPersisten:true}),
  });
  await host.nas.pratinjauPemasangan();
  assert.equal((await host.nas.rotasiAudit() as {berhasil:boolean}).berhasil,true);
  await host.nas.pratinjauPemasangan();
  assert.equal((await host.nas.rotasiAudit() as {berhasil:boolean}).berhasil,true);
  const status=await host.nas.statusRetensiAudit() as {berhasil:boolean;aktif:boolean;jumlahArsip:number};
  assert.equal(status.berhasil,true); assert.equal(status.aktif,true); assert.equal(status.jumlahArsip,2);
  const hasil=await host.nas.terapkanRetensiAudit() as {berhasil:boolean;dihapus:number;jumlahSesudah:number};
  assert.equal(hasil.berhasil,true); assert.equal(hasil.dihapus,1); assert.equal(hasil.jumlahSesudah,1);
  const after=await host.nas.statusRetensiAudit() as {jumlahArsip:number};
  assert.equal(after.jumlahArsip,1,'Retensi harus menyisakan arsip terbaru.');
  izin=false;
  const denied=await host.nas.terapkanRetensiAudit() as {berhasil:boolean};
  assert.equal(denied.berhasil,false,'Penghapusan wajib ditolak tanpa otorisasi administrator.');
  console.log('Fase 348: 7 pemeriksaan integrasi host dan otorisasi retensi lulus.');
 } finally { await rm(root,{recursive:true,force:true}); }
}
void utama();
