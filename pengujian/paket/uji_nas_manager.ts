/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { daftarAplikasiNAS } from '../../src/paket/nas-manager';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}

const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-nas-manager-'));
try {
  const root = path.join(sementara, 'aplikasi');
  fs.mkdirSync(root);

  const folderHalo = path.join(root, 'halo');
  fs.mkdirSync(folderHalo);
  fs.writeFileSync(path.join(folderHalo, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP',
    versiFormat: 1,
    id: 'id.nusantara.halo',
    nama: 'Halo Nusantara',
    versi: '1.2.3',
    target: 'sumber-nusantara',
    abi: 'nusantara-source-v1',
    titikMasuk: 'src/utama.nusantara',
    izin: ['berkas-baca'],
    berkas: [{ jalur: 'src/utama.nusantara', ukuran: 10, sha256: '0'.repeat(64) }],
  }));
  fs.mkdirSync(path.join(root, 'folder-biasa'));
  fs.mkdirSync(path.join(root, 'manifest-rusak'));
  fs.writeFileSync(path.join(root, 'manifest-rusak', 'manifest.nas.json'), '{bukan-json');

  const hasil = daftarAplikasiNAS(root);
  pastikan(hasil.sukses, 'Inventaris harus berhasil untuk direktori aplikasi yang valid.');
  pastikan(hasil.aplikasi.length === 1, 'Hanya instalasi dengan manifest NAS valid yang boleh ditampilkan.');
  pastikan(hasil.aplikasi[0].id === 'id.nusantara.halo', 'ID aplikasi harus dibaca dari manifest.');
  pastikan(hasil.aplikasi[0].versi === '1.2.3', 'Versi aplikasi harus dibaca dari manifest.');
  pastikan(hasil.aplikasi[0].abi === 'nusantara-source-v1', 'ABI harus dipertahankan pada metadata.');
  pastikan(hasil.temuan.length === 1, 'Manifest rusak harus dilaporkan tanpa menghentikan pemindaian.');

  const kosong = daftarAplikasiNAS(path.join(sementara, 'kosong'));
  pastikan(!kosong.sukses, 'Direktori yang tidak ada harus menghasilkan status gagal yang jelas.');

  const bukanDirektori = path.join(sementara, 'berkas');
  fs.writeFileSync(bukanDirektori, 'bukan direktori');
  pastikan(!daftarAplikasiNAS(bukanDirektori).sukses, 'Berkas biasa tidak boleh diterima sebagai direktori aplikasi.');

  console.log(`[NAS Manager] ${lulus} pemeriksaan lulus.`);
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
