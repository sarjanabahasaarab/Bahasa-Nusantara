# Fase 369 — Perbaikan validasi nama arsip pemulihan audit NAS

## Masalah
Pengujian CI setelah Fase 368 menemukan bahwa adapter Pengaturan menolak nama arsip yang sah sebelum membuat rencana pemulihan. Akibatnya, jalur pembatalan native tidak pernah dijalankan dan penanda `dibatalkan` tidak dikembalikan.

## Perbaikan
- Menyamakan pola validasi nama arsip dengan format yang dihasilkan penyimpanan host: `audit-` + 24 digit heksadesimal + `.nas-archive.json`.
- Mempertahankan alur aman Fase 368: rencana SHA-256/ukuran dari host, pemeriksaan ulang arsip, jurnal aktif harus kosong, serta persetujuan native.
- Tidak melonggarkan validasi hash, ukuran, otorisasi, atau pemeriksaan integritas.

## Verifikasi
Workflow Desktop Shell menjalankan kembali pengujian integrasi Fase 347 dan pengujian rencana pemulihan Fase 368. Hasil akhir menunggu CI untuk commit pada cabang perbaikan ini.

## Batas implementasi
Dialog konfirmasi tetap harus disediakan executable host native. Pengujian otomatis menggunakan callback tiruan dan bukan sertifikasi dialog native pada Linux, Windows, atau macOS.
