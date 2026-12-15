import assert from 'node:assert/strict';
import { mkdtemp, mkdir, readFile, lstat, chmod, symlink, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatPencatatAuditNAS } from '../../src/host/paket/audit-paket-nas';
import { buatPenyimpananAuditNASNode } from '../../src/host/paket/audit-paket-nas-node';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 345: dilewati pada platform non-POSIX; adapter Windows harus memakai ACL native.');
    return;
  }
  const akar = await mkdtemp(join(tmpdir(), 'nusantara-audit-v345-'));
  await chmod(akar, 0o700);
  try {
    const lokasi = join(akar, 'audit', 'nas.jsonl');
    const penyimpanan = buatPenyimpananAuditNASNode(lokasi);
    const audit = buatPencatatAuditNAS(penyimpanan);
    const sebelum = await penyimpanan.periksaKeamanan();
    assert.equal(sebelum.aman, false, 'Direktori audit belum dibuat harus dinyatakan belum siap.');
    await audit.catat({
      tindakan: 'pasang', idAplikasi: 'uji.app', berhasil: true,
      alasan: 'Paket berhasil dipasang', waktu: new Date(1700000000000).toISOString(),
    });
    const hasil = await audit.baca(10);
    assert.equal(hasil.length, 1);
    assert.equal(hasil[0].idAplikasi, 'uji.app');
    const status = await penyimpanan.periksaKeamanan();
    assert.equal(status.aman, true);
    const infoDir = await lstat(join(akar, 'audit'));
    const infoFile = await lstat(lokasi);
    assert.equal(infoDir.mode & 0o777, 0o700);
    assert.equal(infoFile.mode & 0o777, 0o600);
    const isi = await readFile(lokasi, 'utf8');
    assert.ok(isi.includes('"tindakan":"pasang"'));

    const symlinkDir = join(akar, 'tautan-audit');
    await symlink(join(akar, 'audit'), symlinkDir);
    const lewatTautan = buatPenyimpananAuditNASNode(join(symlinkDir, 'nas.jsonl'));
    const statusTautan = await lewatTautan.periksaKeamanan();
    assert.equal(statusTautan.aman, false, 'Symlink pada jalur audit harus ditolak.');
    await assert.rejects(() => lewatTautan.fs.mkdir(symlinkDir, { recursive: true, mode: 0o700 }), /symbolic link/);

    const berkasTerlaluTerbuka = join(akar, 'audit', 'terbuka.jsonl');
    const { writeFile } = await import('node:fs/promises');
    await writeFile(berkasTerlaluTerbuka, '{}\n', { mode: 0o644 });
    const penyimpananTerbuka = buatPenyimpananAuditNASNode(berkasTerlaluTerbuka);
    await assert.rejects(() => penyimpananTerbuka.fs.readFile(berkasTerlaluTerbuka, 'utf8'), /izin maksimal 0600/);
    console.log('Fase 345: 10 pemeriksaan filesystem audit native lulus.');
  } finally {
    await rm(akar, { recursive: true, force: true });
  }
}
void utama();
