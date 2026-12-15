# Fase 299 — Superblock Filesystem NUSANTARA

## Tujuan
Menyimpan identitas dan tata letak dasar volume dalam format byte eksplisit, independen dari padding struct C dan endianness CPU.

## Format 64 byte
- Magic delapan byte: `NUSANTAR`.
- Versi format dan ukuran header.
- Ukuran blok, jumlah blok, dan jumlah blok reservasi.
- Awal serta panjang area bitmap.
- Generation 32-bit dan CRC-32 untuk mendeteksi kerusakan header.
- Superblock utama berada pada offset byte 0.

## Operasi
- Validasi tata letak terhadap kapasitas media.
- Format menulis header lalu meminta flush.
- Mount membaca header, memeriksa magic, versi, CRC, kemudian memvalidasi layout sebelum mengembalikan metadata.

## Pengujian
C11 strict + ASan/UBSan menguji format-mount round-trip, kerusakan CRC, layout tidak valid, serta kegagalan baca/tulis/flush.

## Batasan
Belum ada salinan superblock cadangan, jurnal, pemulihan crash, persistensi bitmap allocator, struktur direktori, atau driver perangkat fisik. Ini metadata volume awal, belum filesystem lengkap.
