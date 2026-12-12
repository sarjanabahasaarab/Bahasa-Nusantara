# Phase 263 — Judul Jendela Dinamis

## Tujuan
Memberi aplikasi API untuk menetapkan judul jendela sendiri. Judul yang sama menjadi sumber caption titlebar dan label Taskbar.

## Perubahan
- Menambahkan `title[17]` pada metadata jendela dan API `nusantara_arm64_window_set_title_v1`.
- Panjang judul dibatasi 16 byte ASCII yang dapat dicetak (spasi sampai tilde); UTF-8/non-ASCII belum didukung.
- Judul kosong menghapus judul khusus dan mengembalikan label aplikasi bawaan.
- Judul terlalu panjang, karakter kontrol/non-ASCII, pointer null, dan ID jendela yang tidak ditemukan ditangani dengan status terpisah.
- Renderer titlebar dan Taskbar memprioritaskan judul khusus, lalu memakai label aplikasi bawaan.
- Perhitungan kapasitas perintah memperhitungkan judul dinamis agar buffer kecil ditolak sebelum penulisan.

## Pengujian
Workflow Phase 263 mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan memeriksa penetapan judul, render titlebar/Taskbar, batas 16 karakter, karakter tidak valid, reset judul, dan ID yang tidak ditemukan.

## Batasan
- Hanya ASCII yang dapat dicetak; dukungan UTF-8/aksara Indonesia beraksen dan Unicode belum tersedia.
- Belum diuji pada perangkat ARM64 fisik atau framebuffer nyata.
