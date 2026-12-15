# Phase 256 — Taskbar Desktop ARM64

## Fitur
- Taskbar dasar pada bagian bawah layar.
- Satu tombol representasi untuk setiap jendela pada ruang kerja aktif, termasuk jendela yang diperkecil.
- Penanda visual berbeda untuk jendela aktif, tidak aktif, dan diperkecil.
- Klik tombol memfokuskan jendela atau memulihkan jendela yang diperkecil.

## Validasi
Workflow khusus mengompilasi modul C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji gambar taskbar, aktivasi, pemulihan, batas koordinat, dan kapasitas buffer.

## Batasan
Tombol saat ini berupa indikator warna tanpa judul/ikon aplikasi karena struktur jendela belum memiliki metadata judul dan ikon. Integrasi ke siklus render desktop utama serta input perangkat nyata masih perlu dibuktikan.
