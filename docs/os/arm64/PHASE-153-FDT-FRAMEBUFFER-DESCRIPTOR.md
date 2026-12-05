# Phase 153 — Kontrak descriptor framebuffer FDT

## Tujuan
Menyiapkan validasi ketat atas descriptor framebuffer yang telah didekode dari Device Tree, sebelum rentang memorinya diserahkan sebagai reservasi PMM.

## Validasi
- Resolusi, stride, alamat fisik, dan panjang harus nonzero.
- Format yang diterima: `a8r8g8b8`, `x8r8g8b8`, `a8b8g8r8`, dan `x8b8g8r8` (semua 32-bit).
- Stride minimal harus memuat satu baris piksel.
- Perkalian stride × tinggi dan penjumlahan alamat diperiksa terhadap overflow.
- Panjang buffer harus mencukupi seluruh baris.
- Hasil reservasi dibentuk oleh helper Phase 98/99 dan output dikosongkan saat gagal.

## Batasan penting
Tahap ini **belum mengurai token DTB atau mencari node `compatible = "simple-framebuffer"`**. Pemanggil harus memberikan descriptor yang sudah didekode dan tetap memeriksa bahwa rentang tersebut berada di RAM sebelum memasukkannya ke PMM. Tahap ini juga belum memetakan framebuffer ke ruang virtual atau mengaktifkan display fisik.
