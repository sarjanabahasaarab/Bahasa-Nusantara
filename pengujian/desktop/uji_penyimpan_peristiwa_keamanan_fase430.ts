import assert from 'node:assert/strict';
import { chmod, mkdtemp, mkdir, readFile, realpath, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatPencatatPeristiwaKeamanan } from '../../src/host/keamanan/pencatat-peristiwa-keamanan';
import { buatPenyimpanPeristiwaKeamananNode } from '../../src/host/keamanan/penyimpan-peristiwa-keamanan-node';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 430: dilewati; adapter ACL Windows belum tersedia.');
    return;
  }
  const rootSementara = await mkdtemp(join(tmpdir(), 'nusantara-security-events-v430-'));
  // macOS exposes /var as a symlink to /private/var; use the canonical
  // temporary path so the security test measures symlinks inside its fixture.
  const root = await realpath(rootSementara);
  await chmod(root, 0o700);
  try {
    const dir = join(root, 'keamanan');
    await mkdir(dir, { mode: 0o700 });
    const path = join(dir, 'peristiwa.jsonl');
    const store = buatPenyimpanPeristiwaKeamananNode(path);
    const pemeriksaan = await store.periksaKeamanan();
    assert.equal(pemeriksaan.aman, true, pemeriksaan.alasan.join('; '));
    const recorder = buatPencatatPeristiwaKeamanan(store.api);
    const dasar = {
      domain: 'jaringan_dns' as const, sumber: 'pengaturan_jaringan', aksi: 'ubah_dns',
      hasil: 'berhasil' as const, waktu: '2026-12-13T10:20:30+07:00',
      ringkasan: 'DNS sistem berhasil diperbarui.',
    };
    await Promise.all([
      recorder.catat(dasar),
      recorder.catat({ ...dasar, aksi: 'uji_koneksi', ringkasan: 'Koneksi DNS berhasil diuji.' }),
    ]);
    const validasi = await store.verifikasi();
    assert.equal(validasi.valid, true);
    assert.equal(validasi.jumlah, 2);
    assert.equal((await store.baca(10)).length, 2);

    // Restart penyimpan: data lama tetap terbaca dan rantai dapat dilanjutkan.
    const setelahMulaiUlang = buatPenyimpanPeristiwaKeamananNode(path);
    assert.equal((await setelahMulaiUlang.verifikasi()).jumlah, 2);
    await buatPencatatPeristiwaKeamanan(setelahMulaiUlang.api).catat({
      ...dasar, aksi: 'periksa_kembali', hasil: 'ditolak',
    });
    assert.equal((await setelahMulaiUlang.verifikasi()).jumlah, 3);

    // Baris terakhir tanpa newline harus ditolak sebagai rekaman terpotong.
    const isiUtuh = await readFile(path, 'utf8');
    const pathTerpotong = join(dir, 'peristiwa-terpotong.jsonl');
    await writeFile(pathTerpotong, isiUtuh.slice(0, -1), { mode: 0o600 });
    const jurnalTerpotong = buatPenyimpanPeristiwaKeamananNode(pathTerpotong);
    await assert.rejects(() => jurnalTerpotong.verifikasi(), /rekaman terakhir yang terpotong/);

    // Perubahan byte pada rekaman harus terdeteksi sebelum data diterima/ditambah.
    const isi = await readFile(path, 'utf8');
    await writeFile(path, isi.replace('DNS sistem berhasil diperbarui.', 'DNS sistem telah diubah!'), { mode: 0o600 });
    await assert.rejects(() => setelahMulaiUlang.verifikasi(), /integritas|skema|urutan hash/);
    await assert.rejects(() => buatPencatatPeristiwaKeamanan(setelahMulaiUlang.api).catat({
      ...dasar, aksi: 'tidak_boleh_masuk',
    }), /integritas|skema|urutan hash/);
    console.log('Fase 430 — penyimpanan peristiwa keamanan: pemeriksaan persistensi, urutan, restart, dan deteksi perubahan lulus.');
  } finally { await rm(root, { recursive: true, force: true }); }
}
void utama();
