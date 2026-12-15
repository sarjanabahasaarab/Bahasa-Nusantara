# Fase 295 — Sinkronisasi State Runtime Pengelola Berkas

## Tujuan
Menyelaraskan model controller, pilihan item, dan posisi gulir setelah daftar direktori diperbarui atau operasi metadata selesai.

## Implementasi
- API `nusantara_arm64_fm_runtime_sync_v1` menerima controller, interaction, scroll, dan ukuran viewport grid.
- Memvalidasi keterkaitan interaction dengan controller serta batas jumlah item.
- Menyinkronkan jumlah item dan batas gulir melalui API scroll yang sudah ada.
- Menghapus pilihan yang indeksnya sudah tidak valid setelah daftar berubah.
- Memperbarui pilihan utama pada controller dan menutup menu konteks/konfirmasi jika tidak ada pilihan valid.
- Menolak viewport tidak valid tanpa menerapkan perubahan scroll.

## Validasi
Workflow Fase 295 mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan AddressSanitizer/UndefinedBehaviorSanitizer. Uji mencakup pemilihan, penghapusan metadata, refresh daftar, pembersihan pilihan yang kedaluwarsa, serta viewport tidak valid.

## Batasan
- Sinkronisasi dipanggil oleh pemilik runtime setelah refresh/mutasi; belum otomatis dipasang pada seluruh jalur event.
- Data masih berupa metadata RAM. Belum ada baca/tulis byte berkas ke media penyimpanan.
- Seleksi dipertahankan berdasarkan indeks selama masih valid; belum menggunakan ID item stabil lintas pengurutan.
