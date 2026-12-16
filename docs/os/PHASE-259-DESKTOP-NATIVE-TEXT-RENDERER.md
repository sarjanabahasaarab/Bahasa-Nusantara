# Phase 259 — Renderer Teks Native Desktop

## Tujuan
Menyediakan renderer teks bitmap yang dapat dikonversi menjadi perintah gambar native compositor ARM64.

## Implementasi
- Font bitmap 5×7 untuk huruf Latin A–Z, angka 0–9, spasi, tanda hubung, titik, titik dua, garis miring, dan tanda tanya.
- Huruf kecil dirender sebagai huruf kapital agar label aplikasi tetap terbaca dengan font kecil.
- Setiap baris glyph diubah menjadi rentang persegi panjang horizontal; compositor yang sudah ada dapat mengeksekusinya tanpa perubahan ABI.
- Skala 1–8, panjang maksimum 64 karakter, tanpa alokasi dinamis, dan kapasitas perintah dibatasi.
- Input UTF-8 non-ASCII ditolak secara eksplisit. Label bawaan seperti BERKAS, PERAMBAN, EDITOR, TERMINAL, dan PENGATURAN seluruhnya kompatibel dengan ASCII.

## Pengujian
Workflow khusus mengompilasi renderer dan pengujian dengan C11 serta `-Wall -Wextra -Werror -pedantic`. Pengujian mencakup label huruf besar/kecil, perintah persegi panjang, kapasitas, skala, batas koordinat, UTF-8, dan panjang maksimum.

## Batasan
- Phase ini menyediakan primitive teks; integrasi label ke Start Menu dan Taskbar dilakukan pada tahap berikutnya.
- Belum ada dukungan aksara non-Latin atau aksen UTF-8.
- Belum divalidasi pada framebuffer perangkat ARM64 fisik.
