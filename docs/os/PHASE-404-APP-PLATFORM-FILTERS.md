# Fase 404 — filter platform pada Manajemen Aplikasi

## Perubahan
- Menambahkan filter Semua platform, Linux, Windows, macOS, Android, NUSANTARA OS, dan Tidak diketahui.
- Jumlah per platform dihitung dari inventaris host yang sudah tervalidasi.
- Filter platform bekerja bersamaan dengan pencarian dan filter sumber distribusi Fase 399.
- Klasifikasi memakai katalog terpusat Fase 402; aplikasi dengan asal tidak pasti tetap masuk kategori Tidak diketahui.
- Tombol filter memakai `aria-pressed`, grup berlabel, dan indikator fokus keyboard.
- Filter hanya mengubah tampilan inventaris. Tidak memberikan izin instalasi, penghapusan, atau menjalankan aplikasi lintas platform.

## Pengujian
Jalankan `npm run test:desktop-app-platform-filters-v404`.
