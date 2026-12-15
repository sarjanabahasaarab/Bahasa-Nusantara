# Fase 505 — Pusat Pengaturan dan inventaris Tentang Sistem

## Tujuan
Memperkuat Pusat Pengaturan sebagai pusat kendali tunggal. Halaman Tentang Sistem menampilkan identitas OS, spesifikasi perangkat keras, dan komponen perangkat lunak dalam kelompok yang mudah dibaca.

## Implementasi
- Menambahkan kontrak opsional inventaris sistem pada host native.
- Menormalisasi respons host dengan daftar properti yang diizinkan, batas panjang teks, batas angka, dan pembatasan jumlah runtime.
- Menampilkan identitas NUSANTARA OS dan informasi perangkat lunak/perangkat keras.
- Menandai data yang belum disediakan host native; antarmuka tidak mengarang CPU, RAM, GPU, disk, firmware, driver, atau versi kernel.
- Menyediakan tindakan baca ulang inventaris.

## Kontrak host
Host native dapat menyediakan `informasiSistem.baca()` dan mengembalikan objek dengan tiga bagian: `identitas`, `perangkat`, dan `perangkatLunak`. Semua bidang bersifat opsional. Nilai di luar batas atau tipe yang tidak sesuai diabaikan.

## Batasan
Antarmuka web/pratinjau tidak dapat membuktikan inventaris perangkat keras OS native. Sampai host native menerapkan kontrak tersebut, nilai spesifikasi ditampilkan sebagai belum dilaporkan.

## Pengujian
Uji normalisasi memverifikasi respons valid, tipe tidak sesuai, batas angka, dan respons bukan objek.
