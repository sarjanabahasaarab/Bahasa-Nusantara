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


  // Pemulihan tetap harus menolak staging yang berubah setelah arsip lolos validasi.
  const rootUjiStaging = path.join(sementara, 'uji-staging', 'halo');
  fs.mkdirSync(path.join(rootUjiStaging, 'src'), { recursive: true });
  fs.writeFileSync(path.join(rootUjiStaging, 'manifest.nas.json'), JSON.stringify(manifest, null, 2));
  fs.writeFileSync(path.join(rootUjiStaging, 'src/utama.nusantara'), sumberLama);
  const snapshotUjiStaging = simpanRiwayatVersiNAS(rootUjiStaging);
  pastikan(snapshotUjiStaging.sukses, 'Snapshot uji staging harus berhasil dibuat.');
  const extractAsli = ArchiveBuilder.extractZip;
  (ArchiveBuilder as any).extractZip = (...args: any[]) => {
    const hasil = (extractAsli as any)(...args);
    const tujuanEkstraksi = args[1] as string;
    if (path.basename(path.dirname(tujuanEkstraksi)).startsWith('.nusantara-nas-restore-')) {
      fs.writeFileSync(path.join(tujuanEkstraksi, 'berkas-asing.txt'), 'tidak terdaftar');
    }
    return hasil;
  };
  const pulihStagingAsing = pulihkanVersiRiwayatNAS(rootUjiStaging, '1.0.0');
  (ArchiveBuilder as any).extractZip = extractAsli;
  pastikan(!pulihStagingAsing.sukses, 'Pemulihan harus menolak staging dengan berkas asing setelah ekstraksi.');
  pastikan(fs.readFileSync(path.join(rootUjiStaging, 'src/utama.nusantara'), 'utf8') === sumberLama,
    'Staging yang gagal diverifikasi tidak boleh menggantikan instalasi aktif.');

  // Versi tidak valid harus ditolak sebelum membentuk jalur arsip.
  const traversal = pulihkanVersiRiwayatNAS(root, '../../arsip-luar');
  pastikan(!traversal.sukses, 'Versi dengan komponen jalur harus ditolak sebelum akses arsip.');
  pastikan(fs.readFileSync(path.join(root, 'src/utama.nusantara'), 'utf8') === sumberLama, 'Input versi berbahaya tidak boleh mengubah instalasi aktif.');

  // Arsip berukuran berlebihan ditolak sebelum dibaca ke memori.
  const duplikat = simpanRiwayatVersiNAS(root);
  pastikan(!duplikat.sukses, 'Snapshot versi sama tidak boleh menimpa arsip sebelumnya.');
  const manifestTidakValid = { ...manifest, versi: '01.0.0' };
  fs.writeFileSync(path.join(root, 'manifest.nas.json'), JSON.stringify(manifestTidakValid, null, 2));
  const tolakVersi = simpanRiwayatVersiNAS(root);
  pastikan(!tolakVersi.sukses, 'Versi dengan angka mayor berawalan nol harus ditolak.');

  fs.writeFileSync(path.join(root, 'manifest.nas.json'), JSON.stringify(manifest, null, 2));

  // Snapshot korup tidak boleh ditimpa atau dipakai untuk memulihkan aplikasi.
  const arsipRiwayat = path.join(path.dirname(root), '.nusantara-nas-history', 'id.nusantara.halo', '1.0.0.nas');
  const arsipBesar = path.join(path.dirname(arsipRiwayat), '2.0.0.nas');
  fs.writeFileSync(arsipBesar, Buffer.alloc(0));
  fs.truncateSync(arsipBesar, 257 * 1024 * 1024 + 1);
  const pulihBesar = pulihkanVersiRiwayatNAS(root, '2.0.0');
  pastikan(!pulihBesar.sukses && pulihBesar.pesan.includes('257 MiB'), 'Arsip snapshot yang terlalu besar harus ditolak sebelum dibaca.');
  fs.rmSync(arsipBesar, { force: true });
  const arsipAsli = fs.readFileSync(arsipRiwayat);
  fs.writeFileSync(arsipRiwayat, Buffer.from('arsip riwayat rusak'));
  const pakaiKorup = simpanRiwayatVersiNAS(root, { gunakanJikaSudahAda: true });
  pastikan(!pakaiKorup.sukses, 'Snapshot riwayat yang korup tidak boleh digunakan ulang atau ditimpa.');
  pastikan(fs.readFileSync(arsipRiwayat, 'utf8') === 'arsip riwayat rusak', 'Snapshot korup harus dipertahankan untuk pemeriksaan, bukan ditimpa diam-diam.');
  const kontenAktifSebelum = fs.readFileSync(path.join(root, 'src/utama.nusantara'), 'utf8');
  const pulihKorup = pulihkanVersiRiwayatNAS(root, '1.0.0');
  pastikan(!pulihKorup.sukses, 'Pemulihan harus menolak snapshot riwayat yang korup.');
  pastikan(fs.readFileSync(path.join(root, 'src/utama.nusantara'), 'utf8') === kontenAktifSebelum, 'Snapshot korup tidak boleh mengubah instalasi aktif.');

  // Nama sementara tetap .tmp tidak boleh diikuti ketika membuat snapshot.
  const rootTmpSymlink = path.join(sementara, 'aplikasi-tmp-symlink', 'halo');
  fs.mkdirSync(path.join(rootTmpSymlink, 'src'), { recursive: true });
  fs.writeFileSync(path.join(rootTmpSymlink, 'src/utama.nusantara'), sumberLama);
  fs.writeFileSync(path.join(rootTmpSymlink, 'manifest.nas.json'), JSON.stringify(manifest, null, 2));
  const folderTmpSymlink = path.join(path.dirname(rootTmpSymlink), '.nusantara-nas-history', 'id.nusantara.halo');
  fs.mkdirSync(folderTmpSymlink, { recursive: true });
  const tujuanTmpSymlink = path.join(folderTmpSymlink, '1.0.0.nas');
  const jalurTmpSymlink = tujuanTmpSymlink + '.tmp';
  const berkasLuarTmp = path.join(sementara, 'berkas-luar-snapshot.tmp');
  fs.writeFileSync(berkasLuarTmp, 'JANGAN DITIMPA');
  fs.symlinkSync(berkasLuarTmp, jalurTmpSymlink);
  const snapshotTmpSymlink = simpanRiwayatVersiNAS(rootTmpSymlink);
  pastikan(snapshotTmpSymlink.sukses, 'Snapshot harus berhasil meskipun nama .tmp lama berupa symlink: ' + snapshotTmpSymlink.pesan);
  pastikan(fs.readFileSync(berkasLuarTmp, 'utf8') === 'JANGAN DITIMPA',
    'Pembuatan snapshot tidak boleh menulis melalui symlink .tmp ke berkas luar.');
  pastikan(fs.lstatSync(jalurTmpSymlink).isSymbolicLink(),
    'Symlink .tmp yang sudah ada tidak boleh diikuti atau diubah oleh penulis snapshot.');

  // Direktori riwayat yang berupa symlink tidak boleh mengalihkan penulisan arsip.
  const rootSymlink = path.join(sementara, 'aplikasi-symlink', 'halo');
  fs.mkdirSync(path.join(rootSymlink, 'src'), { recursive: true });
  fs.writeFileSync(path.join(rootSymlink, 'src/utama.nusantara'), sumberLama);
  fs.writeFileSync(path.join(rootSymlink, 'manifest.nas.json'), JSON.stringify(manifest, null, 2));
  const luarRiwayat = path.join(sementara, 'lokasi-riwayat-luar');
  fs.mkdirSync(luarRiwayat, { recursive: true });
  const dasarRiwayatSymlink = path.join(path.dirname(rootSymlink), '.nusantara-nas-history');
  fs.symlinkSync(luarRiwayat, dasarRiwayatSymlink, process.platform === 'win32' ? 'junction' : 'dir');
  const tolakSymlink = simpanRiwayatVersiNAS(rootSymlink);
  pastikan(!tolakSymlink.sukses, 'Pembuatan snapshot harus menolak direktori induk riwayat berupa symlink.');
  pastikan(fs.readdirSync(luarRiwayat).length === 0, 'Penolakan symlink tidak boleh menulis arsip ke lokasi luar.');
  const daftarSymlink = daftarRiwayatVersiNAS(rootSymlink);
  pastikan(!daftarSymlink.sukses, 'Inventaris riwayat harus menolak direktori induk berupa symlink.');
  const pulihSymlink = pulihkanVersiRiwayatNAS(rootSymlink, '1.0.0');
  pastikan(!pulihSymlink.sukses, 'Pemulihan harus menolak direktori induk riwayat berupa symlink.');
  console.log('[NAS History] ' + lulus + ' pemeriksaan lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
