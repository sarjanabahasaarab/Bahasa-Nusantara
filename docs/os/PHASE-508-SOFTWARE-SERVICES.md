# Fase 508 — Manajemen Perangkat Lunak dan Layanan

## Hasil
- Menambahkan modul Manajemen Perangkat Lunak di Toolbox & Perangkat Lunak.
- Menghubungkan modul Layanan Sistem ke halaman inventaris yang sama.
- Menambahkan kontrak opsional `nusantaraNative.perangkatLunak` untuk membaca komponen dan layanan.
- Menambahkan normalisasi data, batas jumlah rekaman, dan pengujian.

## Batasan
Implementasi ini bersifat baca-saja. Tidak menginstal atau menghapus perangkat lunak, memperbarui runtime, maupun memulai/menghentikan layanan. Tindakan tersebut memerlukan otorisasi native, validasi dependensi, audit, dan pemulihan yang aman. Tanpa host native, antarmuka menyatakan data tidak tersedia.

## Pengujian
Jalankan `npx tsx pengujian/desktop/uji_inventaris_perangkat_lunak_fase508.ts`, lalu lint dan build proyek.
