# Phase 593 — Pusat Pengaturan sistem yang dapat dinavigasi

## Perubahan
- Pusat Pengaturan kini menyediakan filter katalog **Semua** dan **Ada integrasi**.
- Filter diterapkan konsisten pada navigasi kategori, daftar modul, dan hasil pencarian global.
- Status katalog menggunakan label yang lebih jujur: **Ada integrasi** atau **Belum tersedia**, bukan menyiratkan seluruh modul sudah operasional.
- Panel khusus yang sudah ada tetap digunakan: koneksi, keamanan sesi, profil, volume UI, skala layar, inventaris perangkat, aplikasi, dan keamanan.
- Tombol navigasi/filter dapat dioperasikan dengan mouse dan keyboard, dengan indikator fokus yang jelas.

## Batasan penting
Filter "Ada integrasi" menunjukkan modul yang mempunyai sebagian antarmuka atau integrasi. Ini tidak berarti setiap fitur di dalam modul sudah didukung oleh perangkat. Kontrol native tetap mengikuti kapabilitas host; fitur tanpa backend tetap ditampilkan sebagai belum tersedia dan tidak membuat perubahan palsu.

## Pengujian
Memperluas kontrak uji pusat pengaturan untuk memastikan filter, pencarian, dan indikator fokus tetap tersedia. Pengujian interaksi desktop dan build CI menjadi gerbang sebelum merge.
