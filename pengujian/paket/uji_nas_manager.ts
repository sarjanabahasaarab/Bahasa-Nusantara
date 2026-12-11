/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { daftarAplikasiNAS, periksaIntegritasInstalasiNAS, periksaKesehatanAplikasiNAS } from '../../src/paket/nas-manager';
import { ArchiveBuilder } from '../../src/build/archive-builder';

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

  // Audit integritas membandingkan ukuran dan SHA-256 semua berkas terhadap manifest.
  const folderAudit = path.join(sementara, 'audit-valid');
  fs.mkdirSync(path.join(folderAudit, 'src'), { recursive: true });
  const isiAudit = 'program Halo\nmulai\n tampilkan("Aman")\nselesai\n';
  const manifestAudit = {
    format: 'NUSANTARA-APP', versiFormat: 1, id: 'id.nusantara.audit',
    nama: 'Audit NAS', versi: '1.0.0', target: 'sumber-nusantara',
    titikMasuk: 'src/utama.nusantara', izin: [],
    berkas: [{ jalur: 'src/utama.nusantara', ukuran: Buffer.byteLength(isiAudit), sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode(isiAudit)) }],
  };
  fs.writeFileSync(path.join(folderAudit, 'src', 'utama.nusantara'), isiAudit);
  fs.writeFileSync(path.join(folderAudit, 'manifest.nas.json'), JSON.stringify(manifestAudit));
  const auditValid = periksaIntegritasInstalasiNAS(folderAudit);
  pastikan(auditValid.sukses && auditValid.valid && auditValid.jumlahBerkasDiperiksa === 1,
    'Instalasi utuh harus lolos audit SHA-256.');
  // Nama berbeda yang menjadi sama pada filesystem case-insensitive harus ditandai.
  const folderKolisi = path.join(sementara, 'audit-kolisi-lintas-platform');
  fs.mkdirSync(folderKolisi);
  const isiA = 'konten A';
  const isiB = 'konten B';
  fs.writeFileSync(path.join(folderKolisi, 'Readme.txt'), isiA);
  fs.writeFileSync(path.join(folderKolisi, 'README.TXT'), isiB);
  const manifestKolisi = {
    ...manifestAudit,
    berkas: [
      { jalur: 'Readme.txt', ukuran: Buffer.byteLength(isiA), sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode(isiA)) },
      { jalur: 'README.TXT', ukuran: Buffer.byteLength(isiB), sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode(isiB)) },
    ],
  };
  fs.writeFileSync(path.join(folderKolisi, 'manifest.nas.json'), JSON.stringify(manifestKolisi));
  const auditKolisi = periksaIntegritasInstalasiNAS(folderKolisi);
  pastikan(auditKolisi.sukses && !auditKolisi.valid &&
    auditKolisi.temuan.some(x => x.includes('bertabrakan setelah normalisasi lintas platform')),
    'Audit instalasi harus menolak nama payload yang bertabrakan lintas platform.');


  fs.writeFileSync(path.join(folderAudit, 'src', 'utama.nusantara'), 'konten telah diubah');
  const auditRusak = periksaIntegritasInstalasiNAS(folderAudit);
  pastikan(auditRusak.sukses && !auditRusak.valid && auditRusak.temuan.some(x => x.includes('Ukuran') || x.includes('Hash')),
    'Perubahan isi aplikasi harus terdeteksi oleh audit integritas.');

  const folderAuditSymlink = path.join(sementara, 'audit-symlink');
  fs.mkdirSync(folderAuditSymlink);
  const targetLuar = path.join(sementara, 'target-luar');
  fs.mkdirSync(targetLuar);
  fs.writeFileSync(path.join(targetLuar, 'utama.nusantara'), isiAudit);
  const manifestSymlink = {
    ...manifestAudit,
    berkas: [{ ...manifestAudit.berkas[0], jalur: 'src/utama.nusantara' }],
  };
  fs.writeFileSync(path.join(folderAuditSymlink, 'manifest.nas.json'), JSON.stringify(manifestSymlink));
  fs.symlinkSync(targetLuar, path.join(folderAuditSymlink, 'src'), process.platform === 'win32' ? 'junction' : 'dir');
  const auditSymlink = periksaIntegritasInstalasiNAS(folderAuditSymlink);
  pastikan(auditSymlink.sukses && !auditSymlink.valid && auditSymlink.temuan.some(x => x.includes('tautan simbolik')),
    'Audit harus menolak komponen direktori instalasi yang berupa symlink.');

  // Berkas tambahan di luar manifest tidak boleh lolos sebagai instalasi bersih.
  const folderAuditTambahan = path.join(sementara, 'audit-tambahan');
  fs.mkdirSync(path.join(folderAuditTambahan, 'src'), { recursive: true });
  fs.writeFileSync(path.join(folderAuditTambahan, 'src', 'utama.nusantara'), isiAudit);
  fs.writeFileSync(path.join(folderAuditTambahan, 'manifest.nas.json'), JSON.stringify(manifestAudit));
  fs.writeFileSync(path.join(folderAuditTambahan, 'payload-tak-terdaftar.bin'), 'data asing');
  const auditTambahan = periksaIntegritasInstalasiNAS(folderAuditTambahan);
  pastikan(auditTambahan.sukses && !auditTambahan.valid &&
    auditTambahan.temuan.some(x => x.includes('Berkas tambahan')),
    'Berkas yang tidak tercantum dalam manifest harus terdeteksi.');

  // Tautan simbolik pada lokasi yang tidak tercantum juga harus terdeteksi.
  const folderAuditSymlinkAsing = path.join(sementara, 'audit-symlink-asing');
  fs.mkdirSync(folderAuditSymlinkAsing);
  fs.writeFileSync(path.join(folderAuditSymlinkAsing, 'manifest.nas.json'), JSON.stringify(manifestAudit));
  fs.mkdirSync(path.join(folderAuditSymlinkAsing, 'src'));
  fs.writeFileSync(path.join(folderAuditSymlinkAsing, 'src', 'utama.nusantara'), isiAudit);
  fs.symlinkSync(targetLuar, path.join(folderAuditSymlinkAsing, 'tautan-asing'), process.platform === 'win32' ? 'junction' : 'dir');
  const auditSymlinkAsing = periksaIntegritasInstalasiNAS(folderAuditSymlinkAsing);
  pastikan(auditSymlinkAsing.sukses && !auditSymlinkAsing.valid &&
    auditSymlinkAsing.temuan.some(x => x.includes('Tautan simbolik')),
    'Tautan simbolik yang tidak tercantum dalam manifest harus terdeteksi.');

  const rootKesehatan = path.join(sementara, 'root-kesehatan');
  const folderKesehatan = path.join(rootKesehatan, 'audit');
  fs.mkdirSync(path.join(folderKesehatan, 'src'), { recursive: true });
  fs.writeFileSync(path.join(folderKesehatan, 'src', 'utama.nusantara'), isiAudit);
  fs.writeFileSync(path.join(folderKesehatan, 'manifest.nas.json'), JSON.stringify(manifestAudit));
  const kesehatanSehat = periksaKesehatanAplikasiNAS(rootKesehatan);
  pastikan(kesehatanSehat.sukses, 'Pemeriksaan kesehatan gabungan harus dapat membaca direktori aplikasi.');
  pastikan(kesehatanSehat.aplikasi.some(x => x.id === 'id.nusantara.audit' && x.sehat),
    'Aplikasi dengan manifest dan payload valid harus dilaporkan sehat.');
  pastikan(kesehatanSehat.aplikasi.some(x => x.id === 'id.nusantara.audit' && x.tindakanDisarankan === 'tidak-ada'),
    'Aplikasi sehat tidak boleh disarankan untuk dipulihkan.');

  // Manifest rusak yang dilewati inventaris tetap harus muncul sebagai temuan kesehatan.
  const rootManifestRusak = path.join(sementara, 'root-manifest-rusak');
  const folderManifestRusak = path.join(rootManifestRusak, 'aplikasi-rusak');
  fs.mkdirSync(folderManifestRusak, { recursive: true });
  fs.writeFileSync(path.join(folderManifestRusak, 'manifest.nas.json'), '{ bukan json');
  const kesehatanManifestRusak = periksaKesehatanAplikasiNAS(rootManifestRusak);
  pastikan(kesehatanManifestRusak.sukses && kesehatanManifestRusak.temuan.length > 0,
    'Pemeriksaan kesehatan harus melaporkan manifest rusak yang dilewati inventaris.');

  // Payload yang berubah harus ditandai tidak sehat dan menghasilkan rekomendasi.
  const rootPayloadRusak = path.join(sementara, 'root-payload-rusak');
  const folderPayloadRusak = path.join(rootPayloadRusak, 'audit');
  fs.mkdirSync(path.join(folderPayloadRusak, 'src'), { recursive: true });
  fs.writeFileSync(path.join(folderPayloadRusak, 'src', 'utama.nusantara'), isiAudit + ' berubah');
  fs.writeFileSync(path.join(folderPayloadRusak, 'manifest.nas.json'), JSON.stringify(manifestAudit));
  const kesehatanPayloadRusak = periksaKesehatanAplikasiNAS(rootPayloadRusak);
  pastikan(kesehatanPayloadRusak.sukses && kesehatanPayloadRusak.aplikasi.some(x => !x.sehat),
    'Payload yang berubah harus dilaporkan tidak sehat oleh pusat kesehatan.');

  const kosong = daftarAplikasiNAS(path.join(sementara, 'kosong'));
  pastikan(!kosong.sukses, 'Direktori yang tidak ada harus menghasilkan status gagal yang jelas.');

  const bukanDirektori = path.join(sementara, 'berkas');
  fs.writeFileSync(bukanDirektori, 'bukan direktori');
  pastikan(!daftarAplikasiNAS(bukanDirektori).sukses, 'Berkas biasa tidak boleh diterima sebagai direktori aplikasi.');

  console.log(`[NAS Manager] ${lulus} pemeriksaan lulus.`);
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
