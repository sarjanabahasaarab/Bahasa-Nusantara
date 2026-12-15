# Fase 373 — Perbaikan sintaks integrasi dialog konfirmasi OS

## Temuan
Workflow GitHub Actions setelah penggabungan Fase 372 gagal pada pemeriksaan TypeScript:
`src/host/paket/host-paket-nas.ts(110,83): TS1127 Invalid character`.

## Akar masalah
Deklarasi `konfirmasiPemulihanArsipNative` tersambung ke baris sebelumnya oleh dua karakter literal backslash dan huruf n (`\\n`), bukan pemisah baris sebenarnya.

## Perbaikan
Memisahkan deklarasi `bolehKelolaAudit` dan `konfirmasiPemulihanArsipNative` menjadi dua baris TypeScript yang sah. Tidak mengubah kebijakan keamanan, callback, maupun alur pemulihan.

## Verifikasi
Workflow CI pada PR ini harus menjalankan ulang TypeScript check dan seluruh tes desktop NAS terkait, termasuk tes adapter dialog Fase 372. Fase ini belum dianggap lulus sampai hasil GitHub Actions menunjukkan sukses.
