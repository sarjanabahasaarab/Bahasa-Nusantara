# Phase 239 — Batas Memori Bitmap Android Native Compositor

## Masalah

Batas buffer piksel native sebesar 16 MiB belum membatasi seluruh memori yang dipakai saat hasil diubah menjadi frame Android. Jalur sebelumnya membuat array `int[]` dan `Bitmap` berdasarkan `width * height`; keduanya dapat memperbesar pemakaian memori jauh di atas buffer piksel.

## Perbaikan

- Tambahkan batas keras 4.194.304 piksel (4 megapiksel) sebelum alokasi array dan Bitmap.
- Perkalian dimensi dilakukan dalam `long` agar tidak mengalami overflow integer 32-bit.
- Dimensi nol/negatif dan ukuran di atas batas ditolak sebelum alokasi.
- Batas buffer piksel 16 MiB dan batas wire 4096 perintah tetap berlaku.

## Pengujian

Unit test Android menguji batas tepat 4 megapiksel, ukuran di atas batas, dimensi nonpositif, dan dimensi yang berpotensi overflow. Workflow Phase 237 membangun APK ARM64 dan menjalankan seluruh unit test Android.

## Batas klaim

Ini memperkuat batas memori pada pratinjau kompositor Android. Belum membuktikan bahwa seluruh UI NUSANTARA dirender melalui compositor native atau bahwa buffer tersebut merupakan framebuffer fisik perangkat.
