/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji snapshot, inventaris, dan pemulihan riwayat versi NAS.
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { ArchiveBuilder } from '../../src/build/archive-builder';
import { simpanRiwayatVersiNAS, daftarRiwayatVersiNAS, pulihkanVersiRiwayatNAS } from '../../src/paket/nas-history';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}
const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-nas-history-'));
try {
  const root = path.join(sementara, 'aplikasi', 'halo');
  fs.mkdirSync(path.join(root, 'src'), { recursive: true });
  const sumberLama = 'tulis "versi lama"';
  const manifest = {
    format: 'NUSANTARA-APP', versiFormat: 1, id: 'id.nusantara.halo',
    nama: 'Halo Nusantara', versi: '1.0.0', target: 'sumber-nusantara',
    abi: 'nusantara-source-v1', titikMasuk: 'src/utama.nusantara',
    izin: [], berkas: [{ jalur: 'src/utama.nusantara', ukuran: Buffer.byteLength(sumberLama), sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode(sumberLama)) }],
  };
  fs.writeFileSync(path.join(root, 'manifest.nas.json'), JSON.stringify(manifest, null, 2));
  fs.writeFileSync(path.join(root, 'src/utama.nusantara'), sumberLama);

  const simpan = simpanRiwayatVersiNAS(root);
  pastikan(simpan.sukses, 'Snapshot versi aktif harus berhasil dibuat: ' + simpan.pesan);
  pastikan(Boolean(simpan.jalur), 'Lokasi snapshot harus dikembalikan.');
  const simpanUlang = simpanRiwayatVersiNAS(root, { gunakanJikaSudahAda: true });
  pastikan(simpanUlang.sukses && simpanUlang.jalur === simpan.jalur, 'Pembuatan snapshot otomatis harus idempoten saat snapshot valid sudah tersedia.');
  const daftar = daftarRiwayatVersiNAS(root);
  pastikan(daftar.sukses && daftar.riwayat.length === 1, 'Riwayat harus menampilkan satu snapshot valid.');
  pastikan(daftar.riwayat[0].versi === '1.0.0', 'Versi snapshot harus sesuai manifest.');

  fs.writeFileSync(path.join(root, 'src/utama.nusantara'), 'konten berubah');
  const pulih = pulihkanVersiRiwayatNAS(root, '1.0.0');
  pastikan(pulih.sukses, 'Snapshot harus dapat dipulihkan: ' + pulih.pesan);
  pastikan(fs.readFileSync(path.join(root, 'src/utama.nusantara'), 'utf8') === sumberLama, 'Konten lama harus kembali utuh.');

  const duplikat = simpanRiwayatVersiNAS(root);
  pastikan(!duplikat.sukses, 'Snapshot versi sama tidak boleh menimpa arsip sebelumnya.');
  const manifestTidakValid = { ...manifest, versi: '01.0.0' };
  fs.writeFileSync(path.join(root, 'manifest.nas.json'), JSON.stringify(manifestTidakValid, null, 2));
  const tolakVersi = simpanRiwayatVersiNAS(root);
  pastikan(!tolakVersi.sukses, 'Versi dengan angka mayor berawalan nol harus ditolak.');
  console.log('[NAS History] ' + lulus + ' pemeriksaan lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
