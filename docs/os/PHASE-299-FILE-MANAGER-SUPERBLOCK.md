# Fase 299 — Superblock Filesystem NUSANTARA

## Tujuan
Menyimpan identitas dan tata letak dasar volume dalam format byte yang eksplisit, independen dari padding struct C dan endianness CPU.

## Format
- Magic `NUSANTRA`? Tidak; delapan byte identitas `NUSANTRA`.
- Versi format dan ukuran header.
- Ukuran blok, jumlah blok, blok reservasi.
- Awal dan panjang area bitmap.
- Generation sederhana dan CRC-32 untuk mendeteksi kerusakan header.
- Superblock utama berada pada offset byte 0.

## Operasi
- Validasi tata letak terhadap kapasitas media.
- Format menulis header lalu meminta flush.
- Mount membaca header, memeriksa magic/versi/CRC, kemudian memvalidasi layout sebelum mengembalikan metadata.

## Pengujian
C11 strict + ASan/UBSan menguji format-mount round-trip, kerusakan CRC, layout tidak valid, dan kegagalan baca/tulis/flush.

## Batasan
Belum ada salinan superblock cadangan, jurnal, pemulihan crash, persistensi bitmap allocator, struktur direktori, atau driver perangkat fisik. Ini metadata volume awal, belum filesystem lengkap.
