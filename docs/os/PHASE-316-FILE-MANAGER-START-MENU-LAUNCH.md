# Fase 316 — Peluncur BERKAS dari Menu Mulai

## Implementasi
- Menghubungkan pilihan tile BERKAS dengan API lifecycle aplikasi File Manager Fase 313.
- Peluncuran BERKAS wajib melewati mount gate dan renderer mount adapter; jika volume belum tervalidasi, peluncuran ditolak.
- Aplikasi lain menggunakan peluncur desktop yang sudah ada.
- Mencatat jendela terakhir, jumlah peluncuran BERKAS/aplikasi lain, dan kegagalan.

## Integrasi pemanggil
Desktop harus membuka menu melalui `nusantara_arm64_fm_start_menu_launch_set_open_v1`, lalu meneruskan koordinat klik tile ke `nusantara_arm64_fm_start_menu_launch_dispatch_v1`. API ini adalah callback peluncur konkret; driver input dan event loop belum mengirim pointer-up secara otomatis.

## Pengujian
Uji menegaskan koordinat tile BERKAS dikenali, tetapi peluncuran gagal dengan aman jika objek mount tervalidasi belum disediakan. Workflow memakai C11 ketat dan ASan/UBSan.
