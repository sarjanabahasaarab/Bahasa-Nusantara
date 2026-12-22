/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { buatPaketNAS, periksaPaketNAS, pasangPaketNAS, perbaruiPaketNAS, pulihkanPembaruanNAS, hapusPaketNAS } from '../../src/paket/nas';
import { ArchiveBuilder } from '../../src/build/archive-builder';
import { buatKunciPenerbitNAS, tandatanganiPaketNAS, buatPernyataanRotasiKunciNAS, verifikasiPernyataanRotasiKunciNAS, verifikasiTandaTanganNAS } from '../../src/paket/nas-signature';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}
// macOS mengekspos /var sebagai symlink ke /private/var. Gunakan akar temp
// kanonis agar pengujian symlink leluhur menguji tautan buatan fixture, bukan
// alias direktori sistem yang sah.
const akarSementaraKanonis = fs.realpathSync(os.tmpdir());
const sementara = fs.mkdtempSync(path.join(akarSementaraKanonis, 'uji-format-nas-'));
try {
  const tanpaJurnal = pulihkanPembaruanNAS(path.join(sementara, 'belum-ada', 'aplikasi'));
  pastikan(tanpaJurnal.sukses, 'Tidak adanya jurnal NAS harus dianggap kondisi normal: ' + tanpaJurnal.pesan);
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
  // Nama berbeda pada Linux dapat bertabrakan pada filesystem case-insensitive.
  const bytesX = new TextEncoder().encode('x');
  const bytesA = new TextEncoder().encode('konten A');
  const bytesB = new TextEncoder().encode('konten B');
  const manifestKolisi = { format: 'NUSANTARA-APP', versiFormat: 1, id: 'id.nusantara.kolisi',
    nama: 'Uji Kolisi', versi: '1.0.0', target: 'sumber-nusantara', titikMasuk: 'utama.nusantara', izin: [],
    berkas: [
      { jalur: 'utama.nusantara', ukuran: 1, sha256: ArchiveBuilder.computeSha256(bytesX) },
      { jalur: 'Readme.txt', ukuran: bytesA.length, sha256: ArchiveBuilder.computeSha256(bytesA) },
      { jalur: 'README.TXT', ukuran: bytesB.length, sha256: ArchiveBuilder.computeSha256(bytesB) },
    ] };
  const paketKolisi = path.join(sementara, 'jalur-bertabrakan.nas');
  // Buat ZIP valid dengan nama unik, lalu ubah kedua header ZIP untuk
  // mensimulasikan arsip berbahaya yang dibuat pihak luar. ArchiveBuilder
  // sendiri memang harus menolak benturan nama sebelum arsip dibuat.
  const arsipNamaUnik = Buffer.from(ArchiveBuilder.createZip([
    { name: 'manifest.nas.json', content: JSON.stringify(manifestKolisi) },
    { name: 'utama.nusantara', content: bytesX },
    { name: 'Readme.txt', content: bytesA },
    { name: 'Xeadme.txt', content: bytesB },
  ]));
  const namaAsal = Buffer.from('Xeadme.txt', 'ascii');
  const namaBertabrakan = Buffer.from('README.TXT', 'ascii');
  let offsetNama = 0;
  let jumlahNamaDiganti = 0;
  while ((offsetNama = arsipNamaUnik.indexOf(namaAsal, offsetNama)) !== -1) {
    namaBertabrakan.copy(arsipNamaUnik, offsetNama);
    offsetNama += namaAsal.length;
    jumlahNamaDiganti++;
  }
  pastikan(jumlahNamaDiganti === 2, 'Fixture ZIP harus mengganti nama pada local header dan central directory.');
  let pembuatMenolakKolisi = false;
  try {
    ArchiveBuilder.createZip([
      { name: 'Readme.txt', content: bytesA },
      { name: 'README.TXT', content: bytesB },
    ]);
  } catch {
    pembuatMenolakKolisi = true;
  }
  pastikan(pembuatMenolakKolisi, 'ArchiveBuilder harus menolak benturan nama lintas platform saat membuat arsip.');
  fs.writeFileSync(paketKolisi, arsipNamaUnik);
  const hasilKolisi = periksaPaketNAS(paketKolisi);
  pastikan(!hasilKolisi.sukses && hasilKolisi.pesan.includes('bertabrakan setelah normalisasi'),
    'Verifier harus menolak nama berkas yang bertabrakan lintas platform.');

  const paketNamaPerangkat = path.join(sementara, 'nama-perangkat-windows.nas');
  const manifestNamaPerangkat = { ...manifestKolisi, berkas: [
    { jalur: 'utama.nusantara', ukuran: 1, sha256: ArchiveBuilder.computeSha256(bytesX) },
    { jalur: 'CON.txt', ukuran: 1, sha256: ArchiveBuilder.computeSha256(bytesX) },
  ] };
  // Buat ZIP dengan nama aman, lalu ubah nama pada kedua header ZIP untuk
  // menguji arsip eksternal yang memakai nama perangkat Windows terlarang.
  const arsipNamaPerangkat = Buffer.from(ArchiveBuilder.createZip([
    { name: 'manifest.nas.json', content: JSON.stringify(manifestNamaPerangkat) },
    { name: 'utama.nusantara', content: bytesX },
    { name: 'XON.txt', content: bytesX },
  ]));
  const namaAmanPerangkat = Buffer.from('XON.txt', 'ascii');
  const namaTerlarangPerangkat = Buffer.from('CON.txt', 'ascii');
  let offsetPerangkat = 0;
  let jumlahNamaPerangkatDiganti = 0;
  while ((offsetPerangkat = arsipNamaPerangkat.indexOf(namaAmanPerangkat, offsetPerangkat)) !== -1) {
    namaTerlarangPerangkat.copy(arsipNamaPerangkat, offsetPerangkat);
    offsetPerangkat += namaAmanPerangkat.length;
    jumlahNamaPerangkatDiganti++;
  }
  pastikan(jumlahNamaPerangkatDiganti === 2, 'Fixture nama perangkat harus mengubah local header dan central directory.');
  fs.writeFileSync(paketNamaPerangkat, arsipNamaPerangkat);
  const hasilNamaPerangkat = periksaPaketNAS(paketNamaPerangkat);
  pastikan(!hasilNamaPerangkat.sukses,
    'Verifier harus menolak nama perangkat Windows yang dicadangkan (sebelum atau saat ekstraksi aman).');

  const paketTanpaTandaTangan = path.join(sementara, 'Halo-tanpa-tanda-tangan.nas');
  fs.copyFileSync(paket, paketTanpaTandaTangan);
  const kunci = buatKunciPenerbitNAS();
  pastikan(kunci.kunciPrivatPEM.includes('PRIVATE KEY') && kunci.kunciPublikPEM.includes('PUBLIC KEY'), 'Generator harus menghasilkan pasangan kunci Ed25519 PEM.');
  const tandaTangan = tandatanganiPaketNAS(paket, kunci, 'NUSANTARA Publisher Test');
  pastikan(tandaTangan.sukses, `Paket harus dapat ditandatangani: ${tandaTangan.pesan}`);
  const verifikasiTandaTangan = periksaPaketNAS(paket, { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
  pastikan(verifikasiTandaTangan.sukses && verifikasiTandaTangan.ditandatangani && verifikasiTandaTangan.tepercaya, 'Paket harus lolos verifikasi tanda tangan dan kunci tepercaya.');

  // Timestamp metadata adalah bukti audit dan harus mengikuti format UTC kanonis.
  const direktoriTandaTanganRusak = path.join(sementara, 'uji-timestamp-tanda-tangan');
  fs.mkdirSync(direktoriTandaTanganRusak, { recursive: true });
  ArchiveBuilder.extractZip(fs.readFileSync(paket), direktoriTandaTanganRusak, { maxEntries: 5001, maxTotalBytes: 257 * 1024 * 1024 });
  const metadataTandaTanganPath = path.join(direktoriTandaTanganRusak, 'signature.nas.json');
  const metadataTandaTangan = JSON.parse(fs.readFileSync(metadataTandaTanganPath, 'utf8'));
  metadataTandaTangan.ditandatanganiPada = 'bukan-timestamp';
  const hasilHelperTimestampRusak = verifikasiTandaTanganNAS(
    metadataTandaTangan,
    fs.readFileSync(path.join(direktoriTandaTanganRusak, 'manifest.nas.json'), 'utf8'),
  );
  pastikan(!hasilHelperTimestampRusak.valid && hasilHelperTimestampRusak.pesan.includes('timestamp ISO 8601 UTC'),
    'Helper verifikasi runtime harus menolak timestamp metadata tanda tangan yang tidak valid.');
  fs.writeFileSync(metadataTandaTanganPath, JSON.stringify(metadataTandaTangan));
  const entriTimestampRusak: Array<{ name: string; content: Uint8Array; mode: number }> = [];
  const kumpulkanTimestampRusak = (direktori: string, awalan = '') => {
    for (const nama of fs.readdirSync(direktori).sort()) {
      const absolut = path.join(direktori, nama);
      const relatif = awalan ? awalan + '/' + nama : nama;
      const stat = fs.lstatSync(absolut);
      if (stat.isDirectory()) kumpulkanTimestampRusak(absolut, relatif);
      else if (stat.isFile()) entriTimestampRusak.push({ name: relatif, content: fs.readFileSync(absolut), mode: stat.mode & 0o777 });
    }
  };
  kumpulkanTimestampRusak(direktoriTandaTanganRusak);
  const paketTimestampRusak = path.join(sementara, 'timestamp-tanda-tangan-rusak.nas');
  fs.writeFileSync(paketTimestampRusak, ArchiveBuilder.createZip(entriTimestampRusak));
  const hasilTimestampRusak = periksaPaketNAS(paketTimestampRusak, { wajibDitandatangani: true });
  pastikan(!hasilTimestampRusak.sukses && hasilTimestampRusak.pesan.includes('timestamp ISO 8601 UTC'),
    'Verifier harus menolak metadata tanda tangan dengan timestamp audit yang tidak valid.');
  const kunciBaruPenerbit = buatKunciPenerbitNAS();
  const pernyataanRotasi = buatPernyataanRotasiKunciNAS(
    'NUSANTARA Publisher Test', kunci, kunciBaruPenerbit.kunciPublikPEM,
  );
  pastikan(verifikasiPernyataanRotasiKunciNAS(pernyataanRotasi, kunci.kunciPublikPEM).valid,
    'Pernyataan rotasi harus dapat diverifikasi dengan kunci penerbit lama.');
  const rotasiDiubah = { ...pernyataanRotasi, idPenerbit: 'penerbit-palsu' };
  pastikan(!verifikasiPernyataanRotasiKunciNAS(rotasiDiubah, kunci.kunciPublikPEM).valid,
    'Perubahan identitas penerbit harus membatalkan bukti rotasi.');
  const kunciLain = buatKunciPenerbitNAS();
  pastikan(!periksaPaketNAS(paket, { kunciPublikTepercayaPEM: kunciLain.kunciPublikPEM }).sukses, 'Kunci publik yang tidak tepercaya harus ditolak.');

  // Direktori induk instalasi berupa symlink harus ditolak agar pemasangan
  // tidak diam-diam diarahkan ke lokasi lain di luar jalur yang diminta.
  const indukLuarInstalasi = path.join(sementara, 'lokasi-asli');
  const indukTautanInstalasi = path.join(sementara, 'lokasi-tautan');
  fs.mkdirSync(indukLuarInstalasi, { recursive: true });
  fs.symlinkSync(indukLuarInstalasi, indukTautanInstalasi, process.platform === 'win32' ? 'junction' : 'dir');
  const pemasanganIndukTautan = pasangPaketNAS(paket, path.join(indukTautanInstalasi, 'aplikasi'));
  pastikan(!pemasanganIndukTautan.sukses, 'Pemasangan harus menolak direktori induk berupa symlink.');
  pastikan(fs.readdirSync(indukLuarInstalasi).length === 0,
    'Pemasangan yang ditolak tidak boleh menulis ke target symlink di luar.');
  fs.unlinkSync(indukTautanInstalasi);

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

  // Symlink pada nama sementara jurnal tetap tidak boleh menjadi target penulisan.
  const tujuanJurnalSymlink = path.join(sementara, 'uji-jurnal-tmp-symlink', 'aplikasi');
  const indukJurnalSymlink = path.dirname(tujuanJurnalSymlink);
  fs.mkdirSync(tujuanJurnalSymlink, { recursive: true });
  const isiLamaJurnalSymlink = 'program Halo\\nmulai\\nselesai\\n';
  fs.mkdirSync(path.join(tujuanJurnalSymlink, 'src'), { recursive: true });
  fs.writeFileSync(path.join(tujuanJurnalSymlink, 'src', 'utama.nusantara'), isiLamaJurnalSymlink);
  fs.writeFileSync(path.join(tujuanJurnalSymlink, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP', versiFormat: 1, id: 'id.nusantara.halo',
    nama: 'Halo Nusantara', versi: '1.2.3', target: 'sumber-nusantara',
    abi: 'nusantara-source-v1', titikMasuk: 'src/utama.nusantara', izin: [],
    berkas: [{ jalur: 'src/utama.nusantara', ukuran: Buffer.byteLength(isiLamaJurnalSymlink),
      sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode(isiLamaJurnalSymlink)) }],
  }));
  const sidikJurnalSymlink = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(tujuanJurnalSymlink))).slice(0, 24);
  const jalurJurnalSymlink = path.join(indukJurnalSymlink, `.nusantara-nas-update-${sidikJurnalSymlink}.json`);
  const jalurTmpTetap = jalurJurnalSymlink + '.tmp';
  const sasaranLuarTmp = path.join(sementara, 'berkas-luar-jurnal-tmp.txt');
  fs.writeFileSync(sasaranLuarTmp, 'JANGAN DITIMPA');
  fs.symlinkSync(sasaranLuarTmp, jalurTmpTetap);
  const proyekJurnalSymlink = path.join(sementara, 'proyek-jurnal-symlink');
  fs.mkdirSync(proyekJurnalSymlink, { recursive: true });
  fs.writeFileSync(path.join(proyekJurnalSymlink, 'utama.nusantara'), 'program Halo\nmulai\nselesai\n');
  const paketJurnalSymlink = path.join(sementara, 'paket-jurnal-symlink.nas');
  const dibuatJurnalSymlink = buatPaketNAS({
    direktoriSumber: proyekJurnalSymlink, berkasKeluaran: paketJurnalSymlink,
    nama: 'Halo Nusantara', id: 'id.nusantara.halo', versi: '1.2.4',
    target: 'sumber-nusantara', titikMasuk: 'utama.nusantara',
  });
  pastikan(dibuatJurnalSymlink.sukses, 'Paket fixture untuk uji symlink jurnal harus berhasil dibuat.');
  const updateJurnalSymlink = perbaruiPaketNAS(paketJurnalSymlink, tujuanJurnalSymlink);
  pastikan(updateJurnalSymlink.sukses, 'Pembaruan harus berhasil dengan nama sementara jurnal eksklusif: ' + updateJurnalSymlink.pesan);
  pastikan(fs.readFileSync(sasaranLuarTmp, 'utf8') === 'JANGAN DITIMPA',
    'Penulisan jurnal tidak boleh mengikuti symlink .tmp atau mengubah berkas di luar transaksi.');
  pastikan(!fs.existsSync(jalurTmpTetap) && !fs.existsSync(jalurJurnalSymlink),
    'Pembersihan harus menghapus symlink sementara dan jurnal tanpa mengikuti target luarnya.');

  // Pembaruan hanya boleh mengganti versi lebih baru dengan ID aplikasi yang sama.
  const proyekBaru = path.join(sementara, 'contoh-aplikasi-baru');
  fs.mkdirSync(path.join(proyekBaru, 'src'), { recursive: true });
  fs.writeFileSync(path.join(proyekBaru, 'src', 'utama.nusantara'), 'program Halo\nmulai\n tampilkan("Halo NAS versi baru")\nselesai\n');
  fs.writeFileSync(path.join(proyekBaru, 'BACA-SAYA.txt'), 'Versi baru.');
  const paketBaru = path.join(sementara, 'Halo-1.2.4.nas');
  const dibuatBaru = buatPaketNAS({
    direktoriSumber: proyekBaru, berkasKeluaran: paketBaru, nama: 'Halo Nusantara',
    id: 'id.nusantara.halo', versi: '1.2.4', target: 'sumber-nusantara',
    titikMasuk: 'src/utama.nusantara', izin: ['berkas-baca'],
  });
  pastikan(dibuatBaru.sukses, 'Paket versi baru harus berhasil dibuat.');
  const tandaTanganBaru = tandatanganiPaketNAS(paketBaru, kunci, 'NUSANTARA Publisher Test');
  pastikan(tandaTanganBaru.sukses, 'Paket versi baru harus ditandatangani sebelum pembaruan tepercaya.');
  const diperbarui = perbaruiPaketNAS(paketBaru, tujuan, {
    wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM,
  });
  pastikan(diperbarui.sukses, 'Pembaruan paket bertanda tangan harus berhasil: ' + diperbarui.pesan);
  const manifestBaru = JSON.parse(fs.readFileSync(path.join(tujuan, 'manifest.nas.json'), 'utf8'));
  pastikan(manifestBaru.versi === '1.2.4', 'Manifest terpasang harus menunjukkan versi baru.');
  pastikan(fs.readFileSync(path.join(tujuan, 'BACA-SAYA.txt'), 'utf8') === 'Versi baru.', 'Payload versi lama harus diganti oleh payload versi baru.');
  const snapshotVersiLama = path.join(path.dirname(tujuan), '.nusantara-nas-history', 'id.nusantara.halo', '1.2.3.nas');
  pastikan(fs.existsSync(snapshotVersiLama), 'API perbaruiPaketNAS harus otomatis menyimpan snapshot versi lama.');
  pastikan(diperbarui.snapshotRiwayat === snapshotVersiLama, 'Hasil API harus mengembalikan lokasi snapshot versi lama.');
  const arsipSnapshot = periksaPaketNAS(snapshotVersiLama);
  pastikan(arsipSnapshot.sukses && arsipSnapshot.manifest?.versi === '1.2.3', 'Snapshot otomatis harus berupa paket lama yang valid.');

  const paketDowngrade = path.join(sementara, 'Halo-downgrade.nas');
  const dibuatDowngrade = buatPaketNAS({
    direktoriSumber: proyek, berkasKeluaran: paketDowngrade, nama: 'Halo Nusantara',
    id: 'id.nusantara.halo', versi: '1.2.3', target: 'sumber-nusantara',
    titikMasuk: 'src/utama.nusantara',
  });
  pastikan(dibuatDowngrade.sukses, 'Paket uji downgrade harus berhasil dibuat.');
  const downgrade = perbaruiPaketNAS(paketDowngrade, tujuan);
  pastikan(!downgrade.sukses, 'Pembaruan harus menolak downgrade.');
  const snapshotDowngradeTidakDibuat = path.join(path.dirname(tujuan), '.nusantara-nas-history', 'id.nusantara.halo', '1.2.4.nas');
  pastikan(!fs.existsSync(snapshotDowngradeTidakDibuat), 'Validasi downgrade harus gagal sebelum membuat snapshot versi aktif.');
  pastikan(JSON.parse(fs.readFileSync(path.join(tujuan, 'manifest.nas.json'), 'utf8')).versi === '1.2.4', 'Penolakan downgrade harus mempertahankan versi terpasang.');

  const proyekIdLain = path.join(sementara, 'proyek-id-lain');
  fs.mkdirSync(proyekIdLain, { recursive: true });
  fs.writeFileSync(path.join(proyekIdLain, 'utama.nusantara'), 'program Lain\nmulai\nselesai\n');
  const paketIdLain = path.join(sementara, 'id-lain.nas');
  const dibuatIdLain = buatPaketNAS({
    direktoriSumber: proyekIdLain, berkasKeluaran: paketIdLain, nama: 'Aplikasi Lain',
    id: 'id.nusantara.aplikasi-lain', versi: '9.0.0', titikMasuk: 'utama.nusantara',
  });
  pastikan(dibuatIdLain.sukses, 'Paket dengan ID berbeda harus dapat dibuat untuk uji penolakan.');
  const idTidakCocok = perbaruiPaketNAS(paketIdLain, tujuan);
  pastikan(!idTidakCocok.sukses, 'Pembaruan harus menolak ID aplikasi yang berbeda.');
  const proyekTargetLain = path.join(sementara, 'proyek-target-lain');
  fs.mkdirSync(proyekTargetLain, { recursive: true });
  fs.writeFileSync(path.join(proyekTargetLain, 'utama.nusantara'), 'program TargetLain\nmulai\nselesai\n');
  const paketTargetLain = path.join(sementara, 'target-lain.nas');
  const dibuatTargetLain = buatPaketNAS({
    direktoriSumber: proyekTargetLain, berkasKeluaran: paketTargetLain,
    nama: 'Halo Nusantara', id: 'id.nusantara.halo', versi: '2.0.0',
    target: 'pc-x86_64', abi: 'nusantara-elf64-v1', titikMasuk: 'utama.nusantara',
  });
  pastikan(dibuatTargetLain.sukses, 'Paket target berbeda harus dapat dibuat untuk uji penolakan.');
  const targetTidakCocok = perbaruiPaketNAS(paketTargetLain, tujuan);
  pastikan(!targetTidakCocok.sukses, 'Pembaruan harus menolak target/ABI yang berbeda dari instalasi lama.');
  pastikan(JSON.parse(fs.readFileSync(path.join(tujuan, 'manifest.nas.json'), 'utf8')).versi === '1.2.4', 'Penolakan ID berbeda harus mempertahankan instalasi saat ini.');

  const paketKorup = path.join(sementara, 'paket-korup.nas');
  fs.writeFileSync(paketKorup, Buffer.from('bukan arsip NAS'));
  const korup = perbaruiPaketNAS(paketKorup, tujuan);
  pastikan(!korup.sukses, 'Pembaruan harus menolak arsip paket yang korup.');
  pastikan(JSON.parse(fs.readFileSync(path.join(tujuan, 'manifest.nas.json'), 'utf8')).versi === '1.2.4', 'Paket korup tidak boleh mengubah instalasi lama.');

  // Kegagalan membuat snapshot karena direktori riwayat tidak aman harus membatalkan update.
  const tujuanRiwayatTidakAman = path.join(sementara, 'uji-riwayat-tidak-aman', 'halo');
  const dipasangUjiRiwayat = pasangPaketNAS(paket, tujuanRiwayatTidakAman);
  pastikan(dipasangUjiRiwayat.sukses, 'Instalasi uji untuk kegagalan snapshot harus berhasil.');
  const proyekVersi125 = path.join(sementara, 'proyek-versi-125');
  fs.mkdirSync(path.join(proyekVersi125, 'src'), { recursive: true });
  fs.writeFileSync(path.join(proyekVersi125, 'src', 'utama.nusantara'), 'program Halo\nmulai\n tampilkan("Versi 1.2.5")\nselesai\n');
  const paketVersi125 = path.join(sementara, 'Halo-1.2.5.nas');
  const dibuat125 = buatPaketNAS({
    direktoriSumber: proyekVersi125, berkasKeluaran: paketVersi125, nama: 'Halo Nusantara',
    id: 'id.nusantara.halo', versi: '1.2.5', target: 'sumber-nusantara',
    titikMasuk: 'src/utama.nusantara',
  });
  pastikan(dibuat125.sukses, 'Paket versi 1.2.5 untuk uji kegagalan snapshot harus berhasil dibuat.');
  const luarRiwayatUpdate = path.join(sementara, 'luar-riwayat-update');
  fs.mkdirSync(luarRiwayatUpdate, { recursive: true });
  const dasarRiwayatUpdate = path.join(path.dirname(tujuanRiwayatTidakAman), '.nusantara-nas-history');
  fs.symlinkSync(luarRiwayatUpdate, dasarRiwayatUpdate, process.platform === 'win32' ? 'junction' : 'dir');
  const updateRiwayatTidakAman = perbaruiPaketNAS(paketVersi125, tujuanRiwayatTidakAman);
  pastikan(!updateRiwayatTidakAman.sukses, 'Update harus dibatalkan jika direktori riwayat berupa symlink.');
  pastikan(JSON.parse(fs.readFileSync(path.join(tujuanRiwayatTidakAman, 'manifest.nas.json'), 'utf8')).versi === '1.2.3',
    'Kegagalan snapshot harus mempertahankan instalasi versi lama tanpa perubahan.');
  pastikan(fs.readdirSync(luarRiwayatUpdate).length === 0, 'Update yang dibatalkan tidak boleh menulis snapshot ke lokasi symlink di luar.');

  // Pemulihan tidak boleh mengikuti direktori induk instalasi yang berupa symlink.
  const indukAsliSymlink = path.join(sementara, 'induk-asli-pemulihan');
  const indukTautanPemulihan = path.join(sementara, 'induk-tautan-pemulihan');
  fs.mkdirSync(indukAsliSymlink, { recursive: true });
  const tujuanDiLuar = path.join(indukAsliSymlink, 'aplikasi');
  const transaksiDiLuar = path.join(indukAsliSymlink, '.nusantara-nas-upgrade-luar');
  fs.mkdirSync(tujuanDiLuar, { recursive: true });
  fs.mkdirSync(path.join(transaksiDiLuar, 'versi-sebelumnya'), { recursive: true });
  fs.writeFileSync(path.join(transaksiDiLuar, 'versi-sebelumnya', 'data.txt'), 'DATA LUAR TETAP');
  const sidikTujuanDiLuar = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(path.join(indukTautanPemulihan, 'aplikasi')))).slice(0, 24);
  const jurnalMelaluiIndukTautan = path.join(indukAsliSymlink, `.nusantara-nas-update-${sidikTujuanDiLuar}.json`);
  fs.writeFileSync(jurnalMelaluiIndukTautan, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: 'aplikasi',
    direktoriSementara: path.basename(transaksiDiLuar), status: 'versi-lama-dipindah',
  }));
  fs.symlinkSync(indukAsliSymlink, indukTautanPemulihan, process.platform === 'win32' ? 'junction' : 'dir');
  const pemulihanIndukTautan = pulihkanPembaruanNAS(path.join(indukTautanPemulihan, 'aplikasi'));
  pastikan(!pemulihanIndukTautan.sukses, 'Pemulihan harus menolak direktori induk yang berupa symlink.');
  pastikan(fs.readFileSync(path.join(transaksiDiLuar, 'versi-sebelumnya', 'data.txt'), 'utf8') === 'DATA LUAR TETAP',
    'Penolakan direktori induk symlink harus mempertahankan cadangan di luar.');
  pastikan(fs.existsSync(jurnalMelaluiIndukTautan), 'Jurnal di luar tidak boleh dihapus melalui direktori induk symlink.');
  fs.unlinkSync(indukTautanPemulihan);

  // Symlink pada komponen leluhur tetap harus ditolak meski komponen anak
  // belum ada; lstat hanya pada induk terakhir akan mengembalikan ENOENT.
  const akarLeluhurLuar = path.join(sementara, 'akar-leluhur-luar');
  const tautanLeluhur = path.join(sementara, 'tautan-leluhur-pemulihan');
  fs.mkdirSync(akarLeluhurLuar, { recursive: true });
  fs.symlinkSync(akarLeluhurLuar, tautanLeluhur, process.platform === 'win32' ? 'junction' : 'dir');
  const pemulihanLeluhurTautan = pulihkanPembaruanNAS(path.join(tautanLeluhur, 'anak-belum-ada', 'aplikasi'));
  pastikan(!pemulihanLeluhurTautan.sukses,
    'Pemulihan harus menolak symlink pada komponen leluhur walaupun direktori induk akhir belum ada.');
  pastikan(fs.readdirSync(akarLeluhurLuar).length === 0,
    'Penolakan symlink leluhur tidak boleh membuat atau mengubah data di luar.');
  fs.unlinkSync(tautanLeluhur);

  // Simulasikan proses mati setelah instalasi lama dipindah ke direktori cadangan.
  const direktoriPulih = path.join(sementara, 'uji-pemulihan', 'aplikasi');
  const indukPulih = path.dirname(direktoriPulih);
  fs.mkdirSync(direktoriPulih, { recursive: true });
  fs.writeFileSync(path.join(direktoriPulih, 'versi.txt'), 'versi-lama');
  const namaTransaksi = '.nusantara-nas-upgrade-simulasi';
  const transaksi = path.join(indukPulih, namaTransaksi);
  fs.mkdirSync(transaksi, { recursive: true });
  fs.renameSync(direktoriPulih, path.join(transaksi, 'versi-sebelumnya'));
  const sidikJalur = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(direktoriPulih))).slice(0, 24);
  const jurnal = path.join(indukPulih, `.nusantara-nas-update-${sidikJalur}.json`);
  fs.writeFileSync(jurnal, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: path.basename(direktoriPulih),
    direktoriSementara: namaTransaksi, status: 'versi-lama-dipindah',
  }));
  const dipulihkan = pulihkanPembaruanNAS(direktoriPulih);
  pastikan(dipulihkan.sukses, 'Jurnal harus memulihkan versi lama setelah simulasi proses terhenti: ' + dipulihkan.pesan);
  pastikan(fs.readFileSync(path.join(direktoriPulih, 'versi.txt'), 'utf8') === 'versi-lama', 'Pemulihan jurnal harus mengembalikan payload versi lama.');
  pastikan(!fs.existsSync(jurnal) && !fs.existsSync(transaksi), 'Jurnal dan direktori transaksi harus dibersihkan setelah pemulihan.');

  // Jika status commit sudah tercatat, versi baru dipertahankan dan cadangan dibersihkan.
  const direktoriCommit = path.join(sementara, 'uji-commit', 'aplikasi');
  const indukCommit = path.dirname(direktoriCommit);
  const transaksiCommit = path.join(indukCommit, '.nusantara-nas-upgrade-commit');
  fs.mkdirSync(direktoriCommit, { recursive: true });
  fs.writeFileSync(path.join(direktoriCommit, 'utama.nusantara'), 'x');
  fs.writeFileSync(path.join(direktoriCommit, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP', versiFormat: 1, nama: 'Aplikasi Uji', id: 'id.nusantara.uji',
    versi: '2.0.0', target: 'sumber-nusantara', titikMasuk: 'utama.nusantara',
    izin: [], berkas: [{ jalur: 'utama.nusantara', ukuran: 1, sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode('x')) }],
  }));
  fs.mkdirSync(path.join(transaksiCommit, 'versi-sebelumnya'), { recursive: true });
  fs.writeFileSync(path.join(transaksiCommit, 'versi-sebelumnya', 'versi.txt'), 'versi-lama');
  const sidikCommit = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(direktoriCommit))).slice(0, 24);
  const jurnalCommit = path.join(indukCommit, `.nusantara-nas-update-${sidikCommit}.json`);
  fs.writeFileSync(jurnalCommit, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: path.basename(direktoriCommit),
    direktoriSementara: path.basename(transaksiCommit), status: 'versi-baru-terpasang',
  }));
  const commitDipulihkan = pulihkanPembaruanNAS(direktoriCommit);
  pastikan(commitDipulihkan.sukses, 'Jurnal berstatus terpasang harus dapat menyelesaikan pembersihan: ' + commitDipulihkan.pesan);
  pastikan(fs.readFileSync(path.join(direktoriCommit, 'utama.nusantara'), 'utf8') === 'x', 'Pemulihan harus mempertahankan payload versi baru yang sudah diverifikasi.');
  pastikan(!fs.existsSync(jurnalCommit) && !fs.existsSync(transaksiCommit), 'Cadangan transaksi selesai harus dibersihkan.');

  // Manifest rusak tidak boleh membuat pemulihan menghapus cadangan versi lama.
  const direktoriRusak = path.join(sementara, 'uji-commit-rusak', 'aplikasi');
  const indukRusak = path.dirname(direktoriRusak);
  const transaksiRusak = path.join(indukRusak, '.nusantara-nas-upgrade-rusak');
  fs.mkdirSync(direktoriRusak, { recursive: true });
  fs.writeFileSync(path.join(direktoriRusak, 'utama.nusantara'), 'payload-rusak');
  fs.writeFileSync(path.join(direktoriRusak, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP', versiFormat: 1, nama: 'Aplikasi Uji', id: 'id.nusantara.uji',
    versi: '2.0.0', target: 'sumber-nusantara', titikMasuk: 'utama.nusantara', izin: [],
    berkas: [{ jalur: 'utama.nusantara', ukuran: 12, sha256: 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa' }],
  }));
  fs.mkdirSync(path.join(transaksiRusak, 'versi-sebelumnya'), { recursive: true });
  fs.writeFileSync(path.join(transaksiRusak, 'versi-sebelumnya', 'versi.txt'), 'versi-lama-utuh');
  const sidikRusak = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(direktoriRusak))).slice(0, 24);
  const jurnalRusak = path.join(indukRusak, '.nusantara-nas-update-' + sidikRusak + '.json');
  fs.writeFileSync(jurnalRusak, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: path.basename(direktoriRusak),
    direktoriSementara: path.basename(transaksiRusak), status: 'versi-baru-terpasang',
  }));
  const gagalPulih = pulihkanPembaruanNAS(direktoriRusak);
  pastikan(!gagalPulih.sukses, 'Pemulihan harus menolak manifest instalasi baru yang rusak.');
  pastikan(fs.readFileSync(path.join(transaksiRusak, 'versi-sebelumnya', 'versi.txt'), 'utf8') === 'versi-lama-utuh',
    'Cadangan versi lama harus tetap utuh jika instalasi baru tidak dapat diverifikasi.');
  pastikan(fs.existsSync(jurnalRusak), 'Jurnal gagal verifikasi harus dipertahankan.');
  // Berkas tambahan yang tidak tercatat juga harus menghentikan pembersihan.
  const direktoriTambahan = path.join(sementara, 'uji-commit-tambahan', 'aplikasi');
  const indukTambahan = path.dirname(direktoriTambahan);
  const transaksiTambahan = path.join(indukTambahan, '.nusantara-nas-upgrade-tambahan');
  fs.mkdirSync(direktoriTambahan, { recursive: true });
  fs.writeFileSync(path.join(direktoriTambahan, 'utama.nusantara'), 'x');
  fs.writeFileSync(path.join(direktoriTambahan, 'data-tak-terdaftar.txt'), 'jangan hapus');
  fs.writeFileSync(path.join(direktoriTambahan, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP', versiFormat: 1, nama: 'Aplikasi Uji', id: 'id.nusantara.uji',
    versi: '2.0.0', target: 'sumber-nusantara', titikMasuk: 'utama.nusantara', izin: [],
    berkas: [{ jalur: 'utama.nusantara', ukuran: 1, sha256: ArchiveBuilder.computeSha256(new TextEncoder().encode('x')) }],
  }));
  fs.mkdirSync(path.join(transaksiTambahan, 'versi-sebelumnya'), { recursive: true });
  fs.writeFileSync(path.join(transaksiTambahan, 'versi-sebelumnya', 'versi.txt'), 'versi-lama-utuh');
  const sidikTambahan = ArchiveBuilder.computeSha256(new TextEncoder().encode(path.resolve(direktoriTambahan))).slice(0, 24);
  const jurnalTambahan = path.join(indukTambahan, '.nusantara-nas-update-' + sidikTambahan + '.json');
  fs.writeFileSync(jurnalTambahan, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: path.basename(direktoriTambahan),
    direktoriSementara: path.basename(transaksiTambahan), status: 'versi-baru-terpasang',
  }));
  const gagalBerkasTambahan = pulihkanPembaruanNAS(direktoriTambahan);
  pastikan(!gagalBerkasTambahan.sukses, 'Pemulihan harus menolak berkas yang tidak tercatat pada manifest.');
  pastikan(fs.readFileSync(path.join(direktoriTambahan, 'data-tak-terdaftar.txt'), 'utf8') === 'jangan hapus',
    'Berkas tambahan tidak boleh dihapus ketika pemulihan ditolak.');
  pastikan(fs.readFileSync(path.join(transaksiTambahan, 'versi-sebelumnya', 'versi.txt'), 'utf8') === 'versi-lama-utuh',
    'Cadangan versi lama harus tetap utuh ketika ditemukan berkas tambahan.');
  pastikan(fs.existsSync(jurnalTambahan), 'Jurnal harus dipertahankan ketika ditemukan berkas tambahan.');


  // Identitas palsu dengan manifest tidak lengkap tidak boleh mengizinkan
  // penghapusan rekursif direktori sembarang.
  const instalasiManifestPalsu = path.join(sementara, 'instalasi-manifest-palsu');
  fs.mkdirSync(instalasiManifestPalsu, { recursive: true });
  fs.writeFileSync(path.join(instalasiManifestPalsu, 'data-penting.txt'), 'JANGAN DIHAPUS');
  fs.writeFileSync(path.join(instalasiManifestPalsu, 'manifest.nas.json'), JSON.stringify({
    format: 'NUSANTARA-APP', versiFormat: 1, id: 'id.nusantara.palsu',
    nama: 'Manifest Palsu', versi: '1.0.0',
  }));
  const hapusManifestPalsu = hapusPaketNAS(instalasiManifestPalsu, 'id.nusantara.palsu');
  pastikan(!hapusManifestPalsu.sukses, 'Penghapusan harus menolak manifest yang tidak memiliki struktur daftar berkas NAS.');
  pastikan(fs.readFileSync(path.join(instalasiManifestPalsu, 'data-penting.txt'), 'utf8') === 'JANGAN DIHAPUS',
    'Direktori dengan manifest palsu atau tidak lengkap harus tetap utuh.');

  // Penghapusan harus menolak direktori instalasi yang diarahkan melalui symlink.
  const tautanInstalasi = path.join(sementara, 'tautan-instalasi-nas');
  fs.symlinkSync(tujuan, tautanInstalasi, process.platform === 'win32' ? 'junction' : 'dir');
  const hapusMelaluiTautan = hapusPaketNAS(tautanInstalasi, 'id.nusantara.halo');
  pastikan(!hapusMelaluiTautan.sukses, 'Penghapusan harus menolak jalur instalasi berupa symlink.');
  pastikan(fs.existsSync(path.join(tujuan, 'manifest.nas.json')) && fs.lstatSync(tautanInstalasi).isSymbolicLink(),
    'Penolakan symlink instalasi harus mempertahankan direktori asli dan tautannya.');
  fs.unlinkSync(tautanInstalasi);

  // Manifest yang berupa symlink tidak boleh dianggap sebagai bukti instalasi.
  const instalasiManifestTautan = path.join(sementara, 'instalasi-manifest-tautan');
  fs.mkdirSync(instalasiManifestTautan, { recursive: true });
  fs.symlinkSync(path.join(tujuan, 'manifest.nas.json'), path.join(instalasiManifestTautan, 'manifest.nas.json'));
  const hapusManifestTautan = hapusPaketNAS(instalasiManifestTautan, 'id.nusantara.halo');
  pastikan(!hapusManifestTautan.sukses, 'Penghapusan harus menolak manifest NAS berupa symlink.');
  pastikan(fs.existsSync(path.join(tujuan, 'manifest.nas.json')) && fs.existsSync(instalasiManifestTautan),
    'Penolakan manifest symlink tidak boleh menghapus target atau direktori pemeriksaan.');

  const idSalah = hapusPaketNAS(tujuan, 'id.nusantara.salah');
  pastikan(!idSalah.sukses, 'Penghapusan harus menolak ID aplikasi yang tidak cocok.');
  // Uninstall harus mempertahankan data tambahan milik pengguna.
  const instalasiDenganDataTambahan = path.join(sementara, 'instalasi-data-tambahan');
  fs.cpSync(tujuan, instalasiDenganDataTambahan, { recursive: true });
  fs.writeFileSync(path.join(instalasiDenganDataTambahan, 'catatan-pengguna.txt'), 'JANGAN DIHAPUS');
  const uninstallDataTambahan = hapusPaketNAS(instalasiDenganDataTambahan, 'id.nusantara.halo');
  pastikan(!uninstallDataTambahan.sukses, 'Uninstall harus menolak direktori yang berisi data tambahan.');
  pastikan(fs.readFileSync(path.join(instalasiDenganDataTambahan, 'catatan-pengguna.txt'), 'utf8') === 'JANGAN DIHAPUS',
    'Data tambahan pengguna harus tetap utuh setelah uninstall ditolak.');

  // Uninstall harus menolak payload yang berubah dari hash manifest.
  const instalasiPayloadBerubah = path.join(sementara, 'instalasi-payload-berubah');
  fs.cpSync(tujuan, instalasiPayloadBerubah, { recursive: true });
  fs.appendFileSync(path.join(instalasiPayloadBerubah, 'BACA-SAYA.txt'), ' PERUBAHAN');
  const uninstallPayloadBerubah = hapusPaketNAS(instalasiPayloadBerubah, 'id.nusantara.halo');
  pastikan(!uninstallPayloadBerubah.sukses, 'Uninstall harus menolak payload yang hash-nya tidak cocok.');
  pastikan(fs.existsSync(path.join(instalasiPayloadBerubah, 'BACA-SAYA.txt')),
    'Payload yang berubah harus tetap dipertahankan untuk pemeriksaan pengguna.');

  // Paket yang dipasang dari arsip bertanda tangan membawa metadata
  // signature.nas.json di samping payload manifest; metadata ini bukan
  // berkas tambahan asing dan tidak boleh membuat uninstall gagal.
  pastikan(fs.existsSync(path.join(tujuan, 'signature.nas.json')),
    'Instalasi paket bertanda tangan harus mempertahankan metadata tanda tangan.');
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
  console.log(`[NAS] ${lulus} pemeriksaan lulus.`);
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
