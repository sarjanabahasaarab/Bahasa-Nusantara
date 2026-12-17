import assert from 'node:assert/strict';
import { chmod, mkdtemp, mkdir, realpath, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';
import { buatPenyimpanPeristiwaKeamananNode } from '../../src/host/keamanan/penyimpan-peristiwa-keamanan-node';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 431: dilewati; backend jurnal POSIX tidak tersedia pada platform ini.');
    return;
  }
  const rootSementara = await mkdtemp(join(tmpdir(), 'nusantara-phase431-'));
  // macOS memetakan /var ke /private/var; gunakan jalur kanonis agar
  // pemeriksaan symlink hanya menguji komponen di dalam fixture.
  const root = await realpath(rootSementara);
  await chmod(root, 0o700);
  try {
    const direktoriAudit = join(root, 'audit');
    await mkdir(direktoriAudit, { mode: 0o700 });
    const penyimpan = buatPenyimpanPeristiwaKeamananNode(join(direktoriAudit, 'keamanan.jsonl'));
    const aman = await penyimpan.periksaKeamanan();
    assert.equal(aman.aman, true, aman.alasan.join('; '));

    const mesin: MesinPaketHostNAS = {
      async pilihPaketNAS() { return '/host/staging/contoh.nas'; },
      async periksaPaketNAS() {
        return {
          idAplikasi: 'aplikasi_contoh', nama: 'Aplikasi Contoh', versi: '1.0.0',
          penerbit: 'penerbit_uji', ditandatangani: true, penerbitTepercaya: true,
          targetKompatibel: true, ukuranByte: 512, izin: ['berkas-baca'],
          dapatDipasang: true, alasan: [],
        };
      },
      async pasangPaketNAS() {
        return { sukses: true, idAplikasi: 'aplikasi_contoh', nama: 'Aplikasi Contoh', versi: '1.0.0', pesan: 'Paket terpasang.' };
      },
      async daftarAplikasiNAS() { return [{ id: 'aplikasi_contoh', nama: 'Aplikasi Contoh', versi: '1.0.0' }]; },
      async hapusPaketNAS() { return { sukses: true, pesan: 'Paket dihapus.' }; },
    };
    const buatHost = (penyimpanPeristiwa: { tulis: (e: any) => Promise<void> }) => buatHostPaketNAS({
      pilihBerkasNative: async () => '/host/staging/contoh.nas',
      otorisasiAdministrator: async () => true,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: '/host/apps',
      lokasiTrustStore: '/host/trust/nas.json',
      targetHost: 'pc-x86_64',
      mesinUji: mesin,
      penyimpanPeristiwaKeamanan: penyimpanPeristiwa,
    });

    const host = buatHost(penyimpan.api);
    const pratinjau = await host.nas.pratinjauPemasangan() as { idPratinjau?: string; idAplikasi?: string };
    assert.equal(pratinjau.idAplikasi, 'aplikasi_contoh');
    assert.equal(typeof pratinjau.idPratinjau, 'string');
    const pemasangan = await host.nas.pasang({
      idPratinjau: pratinjau.idPratinjau!,
      izinDisetujui: ['berkas-baca'],
    }) as { berhasil: boolean };
    assert.equal(pemasangan.berhasil, true);

    const hasil = await penyimpan.baca(20);
    assert.equal(hasil.length, 2);
    assert.deepEqual(hasil.map(e => e.domain), ['paket_nas', 'paket_nas']);
    assert.deepEqual(hasil.map(e => e.aksi), ['pratinjau_paket', 'pasang_paket']);
    assert.ok(hasil.every(e => e.sumber === 'host_paket_nas'));
    assert.ok(hasil.every(e => e.hasil === 'berhasil'));
    assert.equal((await penyimpan.verifikasi()).valid, true);

    // Kegagalan jurnal keamanan terpadu harus menghentikan keberhasilan operasi NAS.
    const hostGagal = buatHost({ async tulis() { throw new Error('jurnal tidak tersedia'); } });
    const ditolak = await hostGagal.nas.pratinjauPemasangan() as { idPratinjau?: string; berhasil?: boolean };
    assert.equal(ditolak.idPratinjau, undefined);
    assert.equal(ditolak.berhasil, false);

    console.log('Fase 431 — integrasi NAS ke jurnal keamanan: persistensi pratinjau/pemasangan dan fail-closed lulus.');
  } finally {
    await rm(rootSementara, { recursive: true, force: true });
  }
}
void utama();
