/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { buatPaketNAS, pasangPaketNAS } from '../../src/paket/nas';
import { buatKunciPenerbitNAS, tandatanganiPaketNAS } from '../../src/paket/nas-signature';
import { percayaKunciPenerbitNAS } from '../../src/paket/nas-trust-store';
import { jalankanPaketNAS, validasiDaftarIzinNAS } from '../../src/paket/nas-runtime';
import { buatRuntimeInterpreterNAS } from '../../src/paket/nas-interpreter-runtime';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}
pastikan(validasiDaftarIzinNAS(['berkas-baca', 'jaringan']) === null, 'Izin resmi yang unik harus diterima.');
pastikan(validasiDaftarIzinNAS(['izin-tidak-dikenal']) !== null, 'Izin yang tidak dikenal harus ditolak.');
pastikan(validasiDaftarIzinNAS(['berkas-baca', 'berkas-baca']) !== null, 'Izin duplikat harus ditolak.');
pastikan(validasiDaftarIzinNAS('berkas-baca') !== null, 'Daftar izin harus berupa larik.');
pastikan(validasiDaftarIzinNAS(['berkas-baca', 'jaringan']) === null, 'Daftar persetujuan resmi yang unik harus diterima.');
pastikan(validasiDaftarIzinNAS(['izin-palsu']) !== null, 'Persetujuan izin tidak dikenal harus ditolak.');
pastikan(validasiDaftarIzinNAS(['jaringan', 'jaringan']) !== null, 'Persetujuan izin duplikat harus ditolak.');

const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-runtime-nas-'));
try {
  const sumber = path.join(sementara, 'sumber');
  fs.mkdirSync(sumber, { recursive: true });
  fs.writeFileSync(path.join(sumber, 'utama.nusantara'), 'program Halo\ngunakan salam\nmulai\n tampilkan(salam.ucapan())\nselesai\n');
  fs.writeFileSync(path.join(sumber, 'salam.nusantara'), 'modul salam\nekspor fungsi ucapan() : teks\nmulai\n kembalikan "Halo runtime"\nselesai\n');
  // Paket sumber boleh membawa aset biner; runtime teks tidak boleh gagal saat snapshot.
  fs.writeFileSync(path.join(sumber, 'ikon.bin'), Buffer.from([0, 255, 10, 128]));
  const paket = path.join(sementara, 'halo.nas');
  const buat = buatPaketNAS({
    direktoriSumber: sumber, berkasKeluaran: paket, nama: 'Halo Runtime',
    id: 'id.nusantara.halo-runtime', target: 'sumber-nusantara',
    titikMasuk: 'utama.nusantara', izin: ['berkas-baca'],
  });
  pastikan(buat.sukses, 'Paket sumber harus dibuat: ' + buat.pesan);
  const kunci = buatKunciPenerbitNAS();
  const tanda = tandatanganiPaketNAS(paket, kunci, 'Penerbit Uji Runtime');
  pastikan(tanda.sukses, 'Paket harus ditandatangani: ' + tanda.pesan);
  const terpasang = path.join(sementara, 'aplikasi', 'halo');
  const pasang = pasangPaketNAS(paket, terpasang, { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
  pastikan(pasang.sukses, 'Paket bertanda tangan harus dipasang: ' + pasang.pesan);

  let panggilan = 0;
  let izinDiteruskan: readonly string[] = [];
  const runtime = {
    target: 'sumber-nusantara' as const,
    abi: 'nusantara-source-v1',
    jalankan: (konteks: { titikMasuk: string; izinDisetujui: readonly string[] }) => {
      panggilan++;
      izinDiteruskan = konteks.izinDisetujui;
      pastikan(fs.existsSync(konteks.titikMasuk), 'Runtime menerima titik masuk yang benar-benar ada.');
      return 'HASIL-UJI';
    },
  };
  const tanpaIzin = await jalankanPaketNAS(terpasang, runtime, { kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
  pastikan(!tanpaIzin.sukses && Number(panggilan) === 0, 'Runtime tidak boleh dipanggil sebelum izin disetujui.');
  const izinPalsu = await jalankanPaketNAS(terpasang, runtime, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['izin-palsu' as any],
  });
  pastikan(!izinPalsu.sukses && Number(panggilan) === 0, 'Runtime harus menolak persetujuan izin yang tidak dikenal.');
  const izinDuplikat = await jalankanPaketNAS(terpasang, runtime, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['berkas-baca', 'berkas-baca'],
  });
  pastikan(!izinDuplikat.sukses && Number(panggilan) === 0, 'Runtime harus menolak persetujuan izin duplikat.');
  const abiSalah = await jalankanPaketNAS(terpasang, { ...runtime, abi: 'abi-tidak-cocok' }, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['berkas-baca'],
  });
  pastikan(!abiSalah.sukses && Number(panggilan) === 0, 'Runtime harus menolak ABI yang tidak cocok.');
  const berhasil = await jalankanPaketNAS(terpasang, runtime, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['berkas-baca', 'jaringan'],
  });
  pastikan(berhasil.sukses && berhasil.hasil === 'HASIL-UJI' && Number(panggilan) === 1, 'Adaptor runtime hanya dipanggil setelah semua pemeriksaan lulus.');
  pastikan(izinDiteruskan.length === 1 && izinDiteruskan[0] === 'berkas-baca', 'Runtime hanya menerima izin yang diminta manifest, bukan izin tambahan.');
  // Integrasi trust store: runtime hanya mengambil kunci berdasarkan identitas penerbit + fingerprint.
  const lokasiTrustStore = path.join(sementara, 'konfigurasi', 'nas-trust-store.json');
  const pendaftaran = percayaKunciPenerbitNAS(lokasiTrustStore, 'Penerbit Uji Runtime', kunci.kunciPublikPEM);
  pastikan(pendaftaran.sukses && Boolean(pendaftaran.sidikJari), 'Kunci penerbit harus didaftarkan eksplisit ke trust store.');
  const melaluiTrustStore = await jalankanPaketNAS(terpasang, runtime, {
    lokasiTrustStoreNAS: lokasiTrustStore, izinDisetujui: ['berkas-baca'],
  });
  pastikan(melaluiTrustStore.sukses && Number(panggilan) === 2,
    'Runtime harus menerima paket hanya setelah menemukan pasangan penerbit + fingerprint tepercaya.');
  const penerbitTidakDikenal = await jalankanPaketNAS(terpasang, runtime, {
    lokasiTrustStoreNAS: path.join(sementara, 'trust-store-lain.json'), izinDisetujui: ['berkas-baca'],
  });
  pastikan(!penerbitTidakDikenal.sukses && Number(panggilan) === 2,
    'Runtime tidak boleh menjalankan paket bila penerbit tidak ada dalam trust store.');
  const sumberKepercayaanGanda = await jalankanPaketNAS(terpasang, runtime, {
    lokasiTrustStoreNAS: lokasiTrustStore, kunciPublikTepercayaPEM: kunci.kunciPublikPEM,
    izinDisetujui: ['berkas-baca'],
  });
  pastikan(!sumberKepercayaanGanda.sukses && Number(panggilan) === 2,
    'Runtime harus menolak konfigurasi dua sumber kepercayaan yang ambigu.');
  const runtimeSumber = buatRuntimeInterpreterNAS({ batasWaktuEksekusiMs: 5000 });
  const hasilInterpreter = await jalankanPaketNAS(terpasang, runtimeSumber, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['berkas-baca'],
  });
  pastikan(
    hasilInterpreter.sukses &&
    hasilInterpreter.hasil?.keluaranGabung === 'Halo runtime' &&
    hasilInterpreter.hasil.abi === 'nusantara-source-v1',
    'Paket NAS sumber harus benar-benar dijalankan oleh interpreter resmi NUSANTARA.'
  );

  // Pemuat modul wajib tunduk pada izin yang sama dengan API berkas.
  const sumberTanpaIzin = path.join(sementara, 'sumber-tanpa-izin');
  fs.mkdirSync(sumberTanpaIzin, { recursive: true });
  fs.writeFileSync(path.join(sumberTanpaIzin, 'utama.nusantara'),
    'program UjiIzin\ngunakan rahasia\nmulai\n tampilkan(rahasia.nilai())\nselesai\n');
  fs.writeFileSync(path.join(sumberTanpaIzin, 'rahasia.nusantara'),
    'modul rahasia\nekspor fungsi nilai() : teks\nmulai\n kembalikan "tidak boleh terbaca"\nselesai\n');
  const paketTanpaIzin = path.join(sementara, 'tanpa-izin.nas');
  const buatTanpaIzin = buatPaketNAS({
    direktoriSumber: sumberTanpaIzin, berkasKeluaran: paketTanpaIzin,
    nama: 'Uji Tanpa Izin', id: 'id.nusantara.uji-tanpa-izin',
    target: 'sumber-nusantara', titikMasuk: 'utama.nusantara', izin: [],
  });
  pastikan(buatTanpaIzin.sukses, 'Paket tanpa izin harus dapat dibentuk untuk uji penolakan.');
  const tandaTanpaIzin = tandatanganiPaketNAS(paketTanpaIzin, kunci, 'Penerbit Uji Runtime');
  pastikan(tandaTanpaIzin.sukses, 'Paket tanpa izin harus dapat ditandatangani.');
  const pasangTanpaIzin = pasangPaketNAS(
    paketTanpaIzin, path.join(sementara, 'aplikasi', 'tanpa-izin'),
    { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM },
  );
  pastikan(pasangTanpaIzin.sukses, 'Paket tanpa izin harus dapat dipasang.');
  const ditolakModul = await jalankanPaketNAS(
    path.join(sementara, 'aplikasi', 'tanpa-izin'), runtimeSumber,
    { kunciPublikTepercayaPEM: kunci.kunciPublikPEM },
  );
  pastikan(
    !ditolakModul.sukses && ditolakModul.pesan.includes("izin 'berkas-baca'"),
    'Pemuat modul harus menolak pembacaan modul saat izin berkas-baca tidak disetujui.',
  );

  fs.writeFileSync(path.join(terpasang, 'utama.nusantara'), 'berkas telah diubah');
  const rusak = await jalankanPaketNAS(terpasang, runtime, {
    kunciPublikTepercayaPEM: kunci.kunciPublikPEM, izinDisetujui: ['berkas-baca'],
  });
  pastikan(!rusak.sukses && Number(panggilan) === 1, 'Runtime harus menolak payload yang berubah setelah pemasangan.');
  console.log('[NAS Runtime] ' + lulus + ' pemeriksaan lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
