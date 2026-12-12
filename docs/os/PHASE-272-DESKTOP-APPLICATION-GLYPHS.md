# Phase 272 — Ikon Aplikasi Desktop NUSANTARA OS

## Perubahan
- Ikon Dock tidak lagi berupa blok warna seragam; setiap aplikasi memiliki bentuk dasar berbeda.
- Panel Mulai menampilkan ikon kecil untuk Berkas, Peramban, Terminal, Pengaturan, dan Galeri.
- Ikon dibuat dari primitif persegi panjang native agar dapat digambar oleh renderer framebuffer ARM64 saat ini.
- Tata letak panel Mulai diperbaiki agar judul aplikasi favorit dan daftar aplikasi tidak saling bertumpuk.

## Batasan
- Ikon ini merupakan glyph awal, bukan aset SVG/PNG final dari paket identitas.
- Belum ada anti-aliasing, sudut membulat, transparansi, atau blur.
- Klik ikon Dock dan daftar aplikasi belum seluruhnya dipetakan ke aksi peluncuran melalui modul scene ini; pengendali shell yang sudah ada tetap menjadi jalur interaksi.
- Perubahan ini belum membuktikan pengujian pada perangkat ARM64 fisik.

## Validasi
Pengujian shell memeriksa bahwa panel Mulai menghasilkan lebih banyak perintah gambar daripada desktop tertutup, selain memeriksa geometri bilah atas, Dock, dan masukan tidak valid. Workflow Phase 270 mengompilasi modul dengan C11, `-Wall -Wextra -Werror -pedantic`, lalu menjalankan pengujian.
