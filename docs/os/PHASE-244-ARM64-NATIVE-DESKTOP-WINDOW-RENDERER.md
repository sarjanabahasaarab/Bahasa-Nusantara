# Phase 244 — Renderer Jendela Desktop Native ARM64

Status: implementasi chrome jendela dan jalur submit melalui desktop session. Belum diaktifkan sebagai pengelola event desktop pada boot.

## Kemampuan

- Mengambil geometri dari pengelola jendela Phase 243.
- Menghasilkan daftar perintah gambar berkapasitas tetap untuk maksimal 16 jendela.
- Mengurutkan jendela dari belakang ke depan; lapisan selalu-di-atas tetap paling depan.
- Menggambar bayangan, bingkai, area isi, dan bilah judul.
- Memberi warna berbeda untuk jendela aktif.
- Mengabaikan jendela yang diminimalkan dan workspace yang tidak sedang dirender.
- Memvalidasi geometri sebelum perintah gambar dibuat.
- Mengirim daftar perintah melalui wire ABI dan desktop session yang sudah ada.

## Batasan

Renderer ini menggambar chrome jendela, bukan isi aplikasi. Ia belum menghubungkan pointer/keyboard, belum mengelola workspace aktif, dan belum dipanggil otomatis dari boot compositor. Pemanggil kernel tetap harus menserialisasi akses session/framebuffer dan memanggil renderer setelah desktop scene dasar.

## Validasi

Workflow Phase 244 mengompilasi pengelola jendela, renderer, dan pengujian dengan C11 ketat (-Wall -Wextra -Werror -pedantic). Pengujian memeriksa urutan lapisan, warna fokus, jendela diminimalkan, penyaringan workspace, dan kapasitas buffer. Status lulus hanya dicatat setelah GitHub Actions selesai sukses.
