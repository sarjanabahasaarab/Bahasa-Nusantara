# Phase 262 — Judul Aplikasi pada Titlebar Jendela

## Tujuan
Menampilkan nama aplikasi bawaan pada titlebar setiap jendela native, menggunakan primitive glyph yang sama dengan Start Menu dan Taskbar.

## Perubahan
- Renderer jendela memakai metadata `app_id` dari Phase 261.
- Label bawaan yang ditampilkan: BERKAS, PERAMBAN, EDITOR, TERMINAL, dan PENGATURAN.
- Label dirender sebagai perintah persegi panjang glyph 5×7 pada titlebar.
- Jendela generik tanpa app_id tidak diberi judul palsu.
- Label hanya digambar ketika lebar titlebar mencukupi dan ruang tombol kontrol tetap terjaga.
- Kapasitas perintah renderer dihitung ulang untuk batas terburuk 10 karakter per jendela.
- Workflow Phase 244, 253, dan 255 diperbarui agar menautkan renderer teks yang kini menjadi dependensi renderer jendela.

## Pengujian
Workflow Phase 262 menggunakan C11 dengan `-Wall -Wextra -Werror -pedantic`. Pengujian memastikan jendela aplikasi menampilkan glyph judul, jendela generik tidak menampilkan caption aplikasi, dan label Pengaturan dapat dirender.

## Batasan
- Judul masih berasal dari ID aplikasi bawaan; judul bebas dari aplikasi belum didukung.
- Font masih bitmap 5×7 dan belum mendukung UTF-8 non-ASCII.
- Belum divalidasi pada framebuffer ARM64 fisik.
