# Fase 517 — validasi ulang dependensi sebelum pemasangan NAS

## Perubahan
- Tepat sebelum operasi pemasangan, UI meminta pemeriksaan dependensi kedua menggunakan token pratinjau yang sama.
- Snapshot terbaru dibandingkan dengan hasil pemeriksaan awal: ID, rentang versi, versi terpasang, dan status.
- Perubahan daftar, versi, status, konflik, atau siklus membatalkan pemasangan dan memperbarui informasi yang ditampilkan.
- Urutan item dari host tidak memengaruhi perbandingan.

## Batas keamanan
Pemeriksaan ulang di UI mengurangi risiko penggunaan hasil preflight yang kedaluwarsa, tetapi bukan pengganti transaksi atomik. Host native tetap wajib memvalidasi token pratinjau, integritas paket, izin, dependensi, dan keadaan sistem kembali di dalam operasi commit yang sama. Tidak ada klaim bahwa pemeriksaan UI menghilangkan seluruh risiko TOCTOU.

## Pengujian
`npx tsx pengujian/desktop/uji_pemeriksaan_dependensi_nas_fase516.ts`
`npm run lint`
`npm run build`
