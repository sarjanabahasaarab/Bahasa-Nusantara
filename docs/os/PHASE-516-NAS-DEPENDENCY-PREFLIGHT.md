# Fase 516 — pemeriksaan dependensi dan konflik versi NAS

## Perubahan
- Antarmuka meminta host native memeriksa dependensi berdasarkan token pratinjau paket.
- Respons diperiksa ketat: ID, rentang versi, versi terpasang, status, duplikasi, batas jumlah entri, konflik, dan siklus.
- Status dependensi hilang/tidak kompatibel/konflik, siklus, respons rusak, API yang tidak tersedia, atau kegagalan host akan mengunci tombol pemasangan.
- Hasil pemeriksaan ditampilkan di dialog pemasangan .NAS.

## Kontrak host native
Host API v1 menyediakan `nas.periksaDependensi({ idPratinjau })` dan mengembalikan `berhasil`, `pesan`, `daftar`, `konflik`, dan `siklus`. Setiap item dependensi memiliki `id`, `versiDiminta`, `versiTerpasang`, dan `status`.

Host wajib menyelesaikan dependensi dari sumber tepercaya, memeriksa tanda tangan/hash dan kebijakan versi, serta mengulang resolusi secara atomik saat commit untuk mencegah perubahan keadaan di antara pemeriksaan dan pemasangan (TOCTOU). UI tidak memasang dependensi dan tidak mengklaim solver native telah tersedia.

## Pengujian
`npx tsx pengujian/desktop/uji_pemeriksaan_dependensi_nas_fase516.ts`
`npm run lint`
`npm run build`
