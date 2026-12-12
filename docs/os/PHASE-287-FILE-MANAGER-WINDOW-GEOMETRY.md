# Fase 287 — Geometri Jendela Pengelola Berkas

## Tujuan
Memetakan koordinat layar ke koordinat lokal area konten jendela serta memotong persegi gambar terhadap area konten.

## Implementasi
- Batas jendela dinyatakan dalam koordinat layar.
- Insets kiri, atas, kanan, dan bawah memisahkan dekorasi jendela dari area konten.
- Koordinat klik memakai titik awal area konten; tepi kanan dan bawah bersifat eksklusif.
- Klik di title bar, border, atau luar jendela ditolak.
- Pemotongan persegi mengembalikan irisan dalam koordinat lokal konten.
- Perhitungan memakai integer 64-bit untuk menghindari overflow.

## Validasi
Workflow mengompilasi C11 dengan peringatan ketat serta AddressSanitizer dan UndefinedBehaviorSanitizer. Tes mencakup pemetaan titik awal/tepi, penolakan klik di luar konten, clipping, viewport tidak valid, dan koordinat dekat batas integer.

## Batasan
Modul ini menjadi fondasi untuk adapter input desktop. Integrasi langsung ke event router/window manager dan hit-test tile dinamis merupakan pekerjaan lanjutan. Operasi berkas masih menggunakan metadata RAM; belum membaca atau menulis byte pada penyimpanan fisik.
