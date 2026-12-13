import assert from 'node:assert/strict';
import { mkdtemp, chmod, mkdir, readFile, lstat, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatPenyimpananArsipAuditNASNode } from '../../src/host/paket/audit-paket-nas-archive-node';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 347: dilewati pada platform non-POSIX; adapter ACL Windows belum tersedia.');
    return;
  }
  const root = await mkdtemp(join(tmpdir(), 'nusantara-archive-v347-'));
  await chmod(root, 0o700);
  try {
    const dir = join(root, 'arsip');
    const store = buatPenyimpananArsipAuditNASNode(dir);
    await store.siapkan();
    const nama = 'audit-' + 'a'.repeat(24) + '.nas-archive.json';
    const isi = '{"format":"uji"}';
    assert.equal(await store.simpanArsipAtomik(nama, isi), isi);
    assert.equal(await store.simpanArsipAtomik(nama, isi), isi, 'Penyimpanan ulang identik harus idempoten.');
    await assert.rejects(() => store.simpanArsipAtomik(nama, '{"berbeda":true}'), /berbeda/);
    assert.equal(await store.bacaArsip(nama), isi);
    const daftar = await store.daftarArsip();
    assert.equal(daftar.length, 1);
    assert.equal(daftar[0].nama, nama);
    const info = await lstat(join(dir, nama));
    assert.equal(info.mode & 0o777, 0o600);

    const journalDir = join(root, 'jurnal');
    await mkdir(journalDir, { mode: 0o700 });
    await chmod(journalDir, 0o700);
    const journal = join(journalDir, 'nas.jsonl');
    const { writeFile } = await import('node:fs/promises');
    await writeFile(journal, 'isi lama', { mode: 0o600 });
    await store.kosongkanJurnalAtomik(journal);
    assert.equal(await readFile(journal, 'utf8'), '');
    await store.pulihkanJurnalAtomik(journal, 'jurnal pulih\\n');
    assert.equal(await readFile(journal, 'utf8'), 'jurnal pulih\\n');
    await assert.rejects(() => store.pulihkanJurnalAtomik(journal, 'tindih'), /kosong/);
    await assert.rejects(() => store.bacaArsip('../di-luar'), /Nama arsip/);
    console.log('Fase 347: 10 pemeriksaan penyimpanan arsip native lulus.');
  } finally { await rm(root, { recursive: true, force: true }); }
}
void utama();
