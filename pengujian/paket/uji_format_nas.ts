/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { buatPaketNAS, periksaPaketNAS, pasangPaketNAS, hapusPaketNAS } from '../../src/paket/nas';
import { buatKunciPenerbitNAS, tandatanganiPaketNAS } from '../../src/paket/nas-signature';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}
const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-format-nas-'));
try {
  const proyek = path.join(sementara, 'contoh-aplikasi');
  fs.mkdirSync(path.join(proyek, 'src'), { recursive: true });
  fs.writeFileSync(path.join(proyek, 'src', 'utama.nusantara'), 'program Halo\nmulai\n tampilkan("Halo NAS")\nselesai\n');
  fs.writeFileSync(path.join(proyek, 'BACA-SAYA.txt'), 'Aplikasi contoh untuk paket NAS.');
  const paket = path.join(sementara, 'Halo.nas');

  const dibuat = buatPaketNAS({
    direktoriSumber: proyek,
    berkasKeluaran: paket,
    nama: 'Halo Nusantara',
    id: 'id.nusantara.halo',
    versi: '1.2.3',
    target: 'sumber-nusantara',
    titikMasuk: 'src/utama.nusantara',
    izin: ['berkas-baca'],
  });
  pastikan(dibuat.sukses, `Paket NAS harus berhasil dibuat: ${dibuat.pesan}`);
  pastikan(fs.existsSync(paket), 'Berkas .nas harus dibuat pada lokasi keluaran.');
  pastikan(dibuat.jumlahBerkas === 2, 'Paket harus memuat kedua berkas proyek.');

  const diperiksa = periksaPaketNAS(paket);
  pastikan(diperiksa.sukses, `Paket NAS harus lolos pemeriksaan: ${diperiksa.pesan}`);
  pastikan(diperiksa.manifest?.id === 'id.nusantara.halo', 'Manifest harus mempertahankan ID aplikasi.');
  pastikan(diperiksa.manifest?.versi === '1.2.3', 'Manifest harus mempertahankan versi aplikasi.');
  pastikan(diperiksa.manifest?.izin[0] === 'berkas-baca', 'Manifest harus mempertahankan daftar izin.');

  const paketTanpaTandaTangan = path.join(sementara, 'Halo-tanpa-tanda-tangan.nas');
  fs.copyFileSync(paket, paketTanpaTandaTangan);
  const kunci = buatKunciPenerbitNAS();
  pastikan(kunci.kunciPrivatPEM.includes('PRIVATE KEY') && kunci.kunciPublikPEM.includes('PUBLIC KEY'), 'Generator harus menghasilkan pasangan kunci Ed25519 PEM.');
  const tandaTangan = tandatanganiPaketNAS(paket, kunci, 'NUSANTARA Publisher Test');
  pastikan(tandaTangan.sukses, `Paket harus dapat ditandatangani: ${tandaTangan.pesan}`);
  const verifikasiTandaTangan = periksaPaketNAS(paket, { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
  pastikan(verifikasiTandaTangan.sukses && verifikasiTandaTangan.ditandatangani && verifikasiTandaTangan.tepercaya, 'Paket harus lolos verifikasi tanda tangan dan kunci tepercaya.');
  const kunciLain = buatKunciPenerbitNAS();
  pastikan(!periksaPaketNAS(paket, { kunciPublikTepercayaPEM: kunciLain.kunciPublikPEM }).sukses, 'Kunci publik yang tidak tepercaya harus ditolak.');

  const tujuan = path.join(sementara, 'terpasang', 'halo');
  const ditolakTanpaTandaTangan = pasangPaketNAS(paketTanpaTandaTangan, path.join(sementara, 'terpasang', 'ditolak'), { wajibDitandatangani: true });
  pastikan(!ditolakTanpaTandaTangan.sukses, 'Pemasangan harus menolak paket tanpa tanda tangan saat kebijakan mewajibkannya.');
  const ditolakPenerbit = pasangPaketNAS(paket, path.join(sementara, 'terpasang', 'penerbit-tidak-tepercaya'), { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunciLain.kunciPublikPEM });
  pastikan(!ditolakPenerbit.sukses, 'Pemasangan harus menolak paket bertanda tangan dari kunci yang tidak tepercaya.');
  const dipasang = pasangPaketNAS(paket, tujuan, { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
  pastikan(dipasang.sukses, `Instalasi NAS harus berhasil: ${dipasang.pesan}`);
  pastikan(fs.existsSync(path.join(tujuan, 'src', 'utama.nusantara')), 'Instalasi harus mengekstrak titik masuk aplikasi.');
  const duplikat = pasangPaketNAS(paket, tujuan);
  pastikan(!duplikat.sukses, 'Instalasi tidak boleh menimpa direktori tujuan yang sudah ada.');

  const idSalah = hapusPaketNAS(tujuan, 'id.nusantara.salah');
  pastikan(!idSalah.sukses, 'Penghapusan harus menolak ID aplikasi yang tidak cocok.');
  const dihapus = hapusPaketNAS(tujuan, 'id.nusantara.halo');
  pastikan(dihapus.sukses, `Penghapusan NAS harus berhasil: ${dihapus.pesan}`);
  pastikan(!fs.existsSync(tujuan), 'Direktori instalasi harus dihapus setelah penghapusan berhasil.');

  const rusak = path.join(sementara, 'rusak.nas');
  const bytes = fs.readFileSync(paket);
  const namaPanjang = bytes.readUInt16LE(26);
  const ekstraPanjang = bytes.readUInt16LE(28);
  const awalPayloadPertama = 30 + namaPanjang + ekstraPanjang;
  bytes[awalPayloadPertama] ^= 0xff;
  fs.writeFileSync(rusak, bytes);
  pastikan(!periksaPaketNAS(rusak).sukses, 'Paket yang korup atau dimodifikasi harus ditolak.');

  const tanpaTitikMasuk = buatPaketNAS({
    direktoriSumber: proyek,
    berkasKeluaran: path.join(sementara, 'invalid.nas'),
    nama: 'Invalid',
    id: 'id.nusantara.invalid',
    titikMasuk: 'src/tidak-ada.nusantara',
  });
  pastikan(!tanpaTitikMasuk.sukses, 'Paket harus menolak titik masuk yang tidak ada.');
  console.log(`[NAS] ${lulus}/21 pemeriksaan lulus.`);
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
