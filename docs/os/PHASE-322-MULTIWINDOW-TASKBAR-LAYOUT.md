# Fase 322 — Tata Letak Bilah Tugas Multi-Jendela

## Tujuan
Menjaga tombol aplikasi pada bilah tugas tetap berada di dalam batas layar dan memastikan area klik sama dengan geometri tombol yang dirender.

## Perubahan
- Menghitung titik awal, lebar tombol, dan jarak antar tombol melalui satu fungsi geometri bersama.
- Lebar tombol menyesuaikan jumlah jendela dan lebar layar, dengan batas maksimum 148 piksel.
- Jika ruang tidak cukup untuk tombol, fungsi gambar tidak menghasilkan tombol yang melampaui batas layar.
- Label hanya digambar jika lebar tombol aktual mencukupi.
- Aktivasi taskbar menggunakan perhitungan geometri yang sama dengan renderer.

## Pengujian
Pengujian integrasi membuat dua jendela, memeriksa penanda status keduanya, dan mengaktifkan jendela kedua melalui koordinat tombolnya.

## Batasan
Tata letak ini memakai daftar jendela workspace aktif dan kapasitas window manager tetap. Pengguliran daftar jendela yang melebihi lebar layar merupakan pekerjaan lanjutan.
