# Phase 271 — Identitas NUSANTARA OS pada Desktop Native

## Perubahan
- Ikon Apple pada bilah menu diganti dengan tanda geometris NUSANTARA OS.
- Ikon profil di panel Mulai menggunakan tanda NUSANTARA OS.
- Ikon pertama Dock menggunakan tanda yang sama.
- Teks identitas pada bilah menu menjadi "NUSANTARA OS".

## Sumber identitas
Acuan bentuk diambil dari aset resmi `assets/branding/nusantara-os-mark.svg` (gerbang emas dan pita merah-putih). Renderer ARM64 saat ini hanya menyediakan perintah persegi panjang; karena itu tanda digambar ulang sebagai bentuk geometris native, bukan memuat SVG secara langsung.

## Batasan
Bentuk native ini adalah interpretasi sederhana untuk tahap awal dan belum setara detail dengan aset SVG. Efek transparansi, blur, bentuk lingkaran/kurva, ikon aplikasi final, serta integrasi interaksi panel Mulai masih merupakan pekerjaan lanjutan.

## Validasi
Menggunakan workflow Phase 270 untuk mengompilasi dan menjalankan pengujian shell native dengan peringatan C11 yang ketat.
