import assert from 'node:assert/strict';
import { mkdtemp, chmod, mkdir, rm, readFile, stat, symlink } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatPenyimpananArsipAuditNASNode } from '../../src/host/paket/audit-paket-nas-archive-node';

async function utama() {
 if (process.platform !== 'linux' && process.platform !== 'darwin') { console.log('Fase 349: uji native dilewati pada platform non-POSIX.'); return; }
 const root=await mkdtemp(join(tmpdir(),'nusantara-export-v349-')); await chmod(root,0o700);
 try {
  const archiveDir=join(root,'arsip'), exportDir=join(root,'ekspor');
  await mkdir(exportDir,{mode:0o700});
  const store=buatPenyimpananArsipAuditNASNode(archiveDir);
  const nama='audit-'+'a'.repeat(24)+'.nas-archive.json';
  const isi=JSON.stringify({format:'fixture-export',isi:'arsip audit'});
  await store.simpanArsipAtomik(nama,isi);
  const hasil=await store.eksporArsipKeJalur(nama,join(exportDir,nama),isi);
  assert.equal(await readFile(hasil.jalur,'utf8'),isi,'Ekspor harus berupa salinan identik.');
  assert.equal(hasil.ukuranByte,Buffer.byteLength(isi));
  const info=await stat(hasil.jalur);
  assert.equal(info.mode & 0o777,0o600,'Berkas ekspor harus privat 0600.');
  await assert.rejects(()=>store.eksporArsipKeJalur(nama,join(exportDir,nama),isi),'Tidak boleh menimpa file tujuan.');
  const linkDir=join(root,'tautan');
  await symlink(exportDir,linkDir);
  await assert.rejects(()=>store.eksporArsipKeJalur(nama,join(linkDir,nama),isi),'Direktori symlink harus ditolak.');
  await assert.rejects(()=>store.eksporArsipKeJalur('arsip-lain.json',join(exportDir,nama),isi),'Nama file tujuan harus cocok.');
  console.log('Fase 349: 5 pemeriksaan ekspor native lulus.');
 } finally { await rm(root,{recursive:true,force:true}); }
}
void utama();
