# Fase 315 — Aksi Menu Mulai Desktop

## Implementasi
- Pengendali aksi menu Mulai menggunakan hit-test tile resmi.
- Pilihan aplikasi dikirim ke callback; callback dapat menghubungkan BERKAS ke lifecycle Fase 313.
- Menu tertutup setelah callback berhasil dan tetap terbuka jika callback gagal.
- Penghitung aksi berhasil, klik di luar tile, dan kegagalan callback.

## Batasan
- Modul ini menyediakan jembatan aksi, bukan callback launcher yang terikat permanen pada semua aplikasi.
- Pemanggil desktop harus memasang callback yang memanggil API lifecycle aplikasi Berkas untuk pilihan BERKAS.
- Event loop belum otomatis mengonsumsi pointer-up untuk memanggil modul ini; integrasi itu menjadi langkah berikutnya.
- Driver input fisik belum ditambahkan.

## Pengujian
Workflow C11 ketat dengan AddressSanitizer dan UndefinedBehaviorSanitizer.
