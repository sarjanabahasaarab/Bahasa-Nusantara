# Phase 274 — Integrasi Pengelola Berkas ke Jendela Desktop

## Perubahan
- Renderer jendela kini mengenali identitas aplikasi bawaan BERKAS.
- Saat jendela BERKAS terlihat, renderer menanamkan scene Pengelola Berkas native ke posisi dan ukuran jendela yang dikelola Window Manager.
- Jendela aplikasi lain tetap menggunakan renderer generik.
- Scene tidak digambar ketika jendela BERKAS diminimalkan.
- Scratch scene ditempatkan di BSS, bukan stack boot 16 KiB; panggilan renderer tetap harus diserialisasi.
- Kapasitas perintah renderer diperbesar secara konservatif untuk scene File Manager.

## Validasi
Workflow Phase 274 mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji:
- pembukaan BERKAS melalui launcher menghasilkan jendela beridentitas aplikasi BERKAS;
- renderer memuat panel sidebar dan ubin folder pada posisi jendela;
- aplikasi Peramban tetap dirender melalui jalur generik;
- jendela BERKAS yang diminimalkan tidak lagi menghasilkan ubin folder.

## Batasan
Ini mengintegrasikan tampilan BERKAS ke Window Manager, bukan operasi filesystem. Isi folder dan lokasi masih data demo; klik ubin, navigasi, pencarian, baca/tulis, salin, pindah, hapus, serta deteksi perangkat belum diimplementasikan. Renderer framebuffer masih terbatas pada persegi panjang opak dan teks bitmap.
