/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import {
  percayaKunciPenerbitNAS,
  cabutKunciPenerbitNAS,
  rotasiKunciPenerbitNAS,
  ambilKunciPublikTepercayaNAS,
  bacaTrustStoreNAS,
} from '../../src/paket/nas-trust-store';
import { buatKunciPenerbitNAS, buatPernyataanRotasiKunciNAS } from '../../src/paket/nas-signature';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}
const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-nas-trust-store-'));
try {
  const lokasi = path.join(sementara, 'data', 'trust-store.json');
  const lama = buatKunciPenerbitNAS();
  const baru = buatKunciPenerbitNAS();
  const asing = buatKunciPenerbitNAS();
  const tambah = percayaKunciPenerbitNAS(lokasi, 'NUSANTARA Publisher Test', lama.kunciPublikPEM);
  pastikan(tambah.sukses && Boolean(tambah.sidikJari), 'Kunci penerbit harus dapat ditambahkan secara eksplisit.');
  pastikan(fs.existsSync(lokasi), 'Trust store harus tersimpan secara persisten.');
  if (process.platform !== 'win32') {
    pastikan((fs.statSync(lokasi).mode & 0o777) === 0o600, 'Berkas trust store harus memiliki izin privat 0600 pada POSIX.');
  }
  pastikan(ambilKunciPublikTepercayaNAS(lokasi, 'NUSANTARA Publisher Test', tambah.sidikJari!).tepercaya,
    'Kunci yang didaftarkan harus dapat diambil kembali sebagai tepercaya.');
  pastikan(percayaKunciPenerbitNAS(lokasi, 'NUSANTARA Publisher Test', lama.kunciPublikPEM).sukses,
    'Operasi tambah ulang kunci yang sama harus idempoten.');
  pastikan(!percayaKunciPenerbitNAS(lokasi, 'Penerbit Lain', lama.kunciPublikPEM).sukses,
    'Fingerprint yang sama tidak boleh terikat ke dua identitas penerbit.');

  const pernyataan = buatPernyataanRotasiKunciNAS('NUSANTARA Publisher Test', lama, baru.kunciPublikPEM);
  pastikan(rotasiKunciPenerbitNAS(lokasi, pernyataan).sukses,
    'Rotasi harus berhasil jika ditandatangani kunci lama yang masih tepercaya.');
  const fingerprintBaru = pernyataan.sidikJariKunciBaru;
  pastikan(ambilKunciPublikTepercayaNAS(lokasi, 'NUSANTARA Publisher Test', fingerprintBaru).tepercaya,
    'Kunci baru hasil rotasi harus menjadi tepercaya.');
  pastikan(!ambilKunciPublikTepercayaNAS(lokasi, 'NUSANTARA Publisher Test', tambah.sidikJari!).tepercaya,
    'Kunci lama yang dirotasi tidak boleh lagi digunakan untuk verifikasi baru.');
  pastikan(!rotasiKunciPenerbitNAS(lokasi, pernyataan).sukses,
    'Pernyataan rotasi yang sama tidak boleh diterapkan dua kali.');

  const tambahAsing = percayaKunciPenerbitNAS(lokasi, 'Penerbit Asing', asing.kunciPublikPEM);
  pastikan(tambahAsing.sukses, 'Penerbit kedua harus dapat didaftarkan.');
  pastikan(cabutKunciPenerbitNAS(lokasi, 'Penerbit Asing', tambahAsing.sidikJari!, 'Kunci bocor').sukses,
    'Kunci penerbit harus dapat dicabut.');
  pastikan(!ambilKunciPublikTepercayaNAS(lokasi, 'Penerbit Asing', tambahAsing.sidikJari!).tepercaya,
    'Kunci yang dicabut tidak boleh lagi dianggap tepercaya.');
  pastikan(!percayaKunciPenerbitNAS(lokasi, 'Penerbit Asing', asing.kunciPublikPEM).sukses,
    'Kunci yang dicabut tidak boleh dipulihkan melalui operasi tambah biasa.');

  const store = bacaTrustStoreNAS(lokasi);
  pastikan(store.penerbit.length === 2, 'Daftar penerbit harus bertahan setelah baca ulang.');
  pastikan(store.penerbit.flatMap(p => p.kunci).length === 3, 'Riwayat kunci lama, baru, dan dicabut harus dipertahankan.');
  const lokasiRusak = path.join(sementara, 'rusak.json');
  fs.writeFileSync(lokasiRusak, JSON.stringify({ format: 'SALAH', versi: 1, penerbit: [] }));
  pastikan(!ambilKunciPublikTepercayaNAS(lokasiRusak, 'NUSANTARA Publisher Test', fingerprintBaru).tepercaya,
    'Trust store dengan format yang tidak dikenal harus gagal tertutup.');
  const lokasiSymlink = path.join(sementara, 'symlink.json');
  fs.symlinkSync(lokasi, lokasiSymlink);
  pastikan(!percayaKunciPenerbitNAS(lokasiSymlink, 'Penerbit Jahat', buatKunciPenerbitNAS().kunciPublikPEM).sukses,
    'Trust store berupa tautan simbolik harus ditolak.');
  const direktoriAsli = path.join(sementara, 'direktori-asli');
  fs.mkdirSync(direktoriAsli);
  const direktoriAlias = path.join(sementara, 'direktori-alias');
  fs.symlinkSync(direktoriAsli, direktoriAlias, process.platform === 'win32' ? 'junction' : 'dir');
  pastikan(!percayaKunciPenerbitNAS(path.join(direktoriAlias, 'anak', 'trust.json'), 'Penerbit Alias',
    buatKunciPenerbitNAS().kunciPublikPEM).sukses,
    'Rantai direktori trust store yang melewati symlink harus ditolak.');
  console.log(`[NAS trust store] ${lulus} pemeriksaan lulus.`);
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
