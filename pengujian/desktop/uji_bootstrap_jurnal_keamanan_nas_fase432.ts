import assert from 'node:assert/strict';
import { chmod, mkdtemp, realpath, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import { buatPenyimpanPeristiwaKeamananNode } from '../../src/host/keamanan/penyimpan-peristiwa-keamanan-node';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 432: dilewati; adapter jurnal POSIX belum tersedia pada platform ini.');
    return;
  }
  const rootSementara = await mkdtemp(join(tmpdir(), 'nusantara-phase432-'));
  // macOS memetakan /var ke /private/var. Kanonisasi akar fixture agar
  // pemeriksaan anti-symlink hanya menilai direktori yang dibuat pengujian.
  const root = await realpath(rootSementara);
  await chmod(root, 0o700);
  try {
    const lokasiJurnal = join(root, 'keamanan', 'peristiwa.jsonl');
    const mesin: MesinPaketHostNAS = {
      async pilihPaketNAS() { return '/host/staging/aplikasi.nas'; },
      async periksaPaketNAS() {
        return {
          idAplikasi: 'aplikasi_bootstrap', nama: 'Aplikasi Bootstrap', versi: '1.0.0',
          penerbit: 'penerbit_uji', ditandatangani: true, penerbitTepercaya: true,
          targetKompatibel: true, ukuranByte: 1024, izin: ['berkas-baca'],
          dapatDipasang: true, alasan: [],
        };
      },
      async pasangPaketNAS() {
        return { sukses: true, idAplikasi: 'aplikasi_bootstrap', nama: 'Aplikasi Bootstrap', versi: '1.0.0', pesan: 'Terpasang.' };
      },
      async daftarAplikasiNAS() { return []; },
      async hapusPaketNAS() { return { sukses: true, pesan: 'Dihapus.' }; },
    };
    const host = buatHostPaketNAS({
      pilihBerkasNative: async () => '/host/staging/aplikasi.nas',
      otorisasiAdministrator: async () => true,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: '/host/apps',
      lokasiTrustStore: '/host/trust/nas.json',
      targetHost: 'pc-x86_64',
      mesinUji: mesin,
      lokasiJurnalPeristiwaKeamanan: lokasiJurnal,
    });

    const pratinjau = await host.nas.pratinjauPemasangan() as { idPratinjau?: string; idAplikasi?: string };
    assert.equal(pratinjau.idAplikasi, 'aplikasi_bootstrap');
    assert.equal(typeof pratinjau.idPratinjau, 'string');
    const pemasangan = await host.nas.pasang({
      idPratinjau: pratinjau.idPratinjau!,
      izinDisetujui: ['berkas-baca'],
    }) as { berhasil: boolean };
    assert.equal(pemasangan.berhasil, true);

    // Baca dengan instance baru untuk membuktikan data benar-benar berada di disk.
    const pembacaBaru = buatPenyimpanPeristiwaKeamananNode(lokasiJurnal);
    const peristiwa = await pembacaBaru.baca(10);
    assert.deepEqual(peristiwa.map(e => e.aksi), ['pratinjau_paket', 'pasang_paket']);
    assert.ok(peristiwa.every(e => e.domain === 'paket_nas' && e.sumber === 'host_paket_nas'));
    assert.ok(peristiwa.every(e => e.hasil === 'berhasil'));
    assert.equal((await pembacaBaru.verifikasi()).jumlah, 2);

    // Lokasi yang dikendalikan renderer atau relatif tidak boleh diterima.
    assert.throws(() => buatHostPaketNAS({
      pilihBerkasNative: async () => null,
      otorisasiAdministrator: async () => false,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: '/host/apps',
      lokasiTrustStore: '/host/trust/nas.json',
      targetHost: 'pc-x86_64',
      lokasiJurnalPeristiwaKeamanan: 'keamanan/peristiwa.jsonl',
    }), /jalur absolut tetap/);

    // Kerusakan jurnal yang sudah ada harus menggagalkan operasi berikutnya.
    const rusak = buatHostPaketNAS({
      pilihBerkasNative: async () => '/host/staging/aplikasi.nas',
      otorisasiAdministrator: async () => true,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: '/host/apps',
      lokasiTrustStore: '/host/trust/nas.json',
      targetHost: 'pc-x86_64',
      mesinUji: mesin,
      lokasiJurnalPeristiwaKeamanan: lokasiJurnal,
    });
    const fs = await import('node:fs/promises');
    const isi = await fs.readFile(lokasiJurnal, 'utf8');
    await fs.writeFile(lokasiJurnal, isi.replace('Operasi pratinjau NAS', 'Operasi diubah NAS'), { mode: 0o600 });
    const hasilRusak = await rusak.nas.pratinjauPemasangan() as { berhasil?: boolean; idPratinjau?: string };
    assert.equal(hasilRusak.berhasil, false);
    assert.equal(hasilRusak.idPratinjau, undefined);

    console.log('Fase 432 — bootstrap NAS membangun jurnal persisten otomatis, membaca ulang dari disk, menolak jalur relatif, dan gagal-tertutup saat jurnal rusak.');
  } finally {
    await rm(rootSementara, { recursive: true, force: true });
  }
}
void utama();
