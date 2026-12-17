import assert from 'node:assert/strict';
import { chmod, mkdtemp, realpath, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { HostLayananPengaturan, type BackendPengaturanNative } from '../../src/host/pengaturan/host-layanan-pengaturan';
import { buatPenyimpanPeristiwaKeamananNode } from '../../src/host/keamanan/penyimpan-peristiwa-keamanan-node';
import type { NilaiPengaturan, PengaturanKunci } from '../../src/desktop/settings/layanan-pengaturan';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 433: dilewati; penyimpan jurnal POSIX belum tersedia pada platform ini.');
    return;
  }
  const rootSementara = await mkdtemp(join(tmpdir(), 'nusantara-phase433-'));
  // macOS memetakan /var ke /private/var; kanonisasi agar pemeriksaan
  // anti-symlink tidak salah menolak alias sistem pada jalur sementara.
  const root = await realpath(rootSementara);
  await chmod(root, 0o700);
  try {
    const penyimpan = buatPenyimpanPeristiwaKeamananNode(join(root, 'keamanan', 'peristiwa.jsonl'));
    const nilai = new Map<PengaturanKunci, NilaiPengaturan>([['wifi', false]]);
    let hasilBackend: { berhasil: true; nilai: NilaiPengaturan } | { berhasil: false; kode: 'LAYANAN_GAGAL'; pesan: string } =
      { berhasil: true, nilai: true };
    const backend: BackendPengaturanNative = {
      async kapabilitas() { return { wifi: true }; },
      async baca(kunci) {
        const v = nilai.get(kunci);
        return v === undefined ? { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Tidak tersedia.' } : { berhasil: true, nilai: v };
      },
      async terapkan(kunci, v) {
        if (!hasilBackend.berhasil) return hasilBackend;
        nilai.set(kunci, v);
        return { berhasil: true, nilai: v };
      },
    };

    const host = new HostLayananPengaturan(backend, () => true, penyimpan.api);
    const berhasil = await host.terapkan('wifi', true);
    assert.equal(berhasil.berhasil, true);
    const dibacaUlang = buatPenyimpanPeristiwaKeamananNode(join(root, 'keamanan', 'peristiwa.jsonl'));
    let peristiwa = await dibacaUlang.baca(10);
    assert.equal(peristiwa.length, 1);
    assert.equal(peristiwa[0].domain, 'layanan_sistem');
    assert.equal(peristiwa[0].sumber, 'pengaturan_host');
    assert.equal(peristiwa[0].aksi, 'ubah_wifi');
    assert.equal(peristiwa[0].hasil, 'berhasil');
    assert.ok(!peristiwa[0].ringkasan.includes('true'));

    const hostDitolak = new HostLayananPengaturan(backend, () => false, penyimpan.api);
    const ditolak = await hostDitolak.terapkan('wifi', false);
    assert.equal(ditolak.berhasil, false);
    peristiwa = await dibacaUlang.baca(10);
    assert.equal(peristiwa.length, 2);
    assert.equal(peristiwa[1].hasil, 'ditolak');

    hasilBackend = { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Perangkat gagal.' };
    const gagal = await host.terapkan('wifi', false);
    assert.equal(gagal.berhasil, false);
    peristiwa = await dibacaUlang.baca(10);
    assert.equal(peristiwa.length, 3);
    assert.equal(peristiwa[2].hasil, 'gagal');
    assert.equal((await dibacaUlang.verifikasi()).valid, true);

    const hostJurnalRusak = new HostLayananPengaturan(backend, () => true, {
      async tulis() { throw new Error('jurnal tidak tersedia'); },
    });
    const peringatan = await hostJurnalRusak.terapkan('wifi', true);
    assert.equal(peringatan.berhasil, false);
    assert.equal(peringatan.peringatanAudit, 'Operasi sistem sudah diproses, tetapi jurnal keamanan gagal diperbarui.');

    host.tutup();
    hostDitolak.tutup();
    hostJurnalRusak.tutup();
    console.log('Fase 433 — pencatatan perubahan Pengaturan host: berhasil, ditolak, gagal, dan peringatan jurnal diuji.');
  } finally {
    await rm(rootSementara, { recursive: true, force: true });
  }
}
void utama();
