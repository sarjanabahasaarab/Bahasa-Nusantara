# Fase 298 — Pengelola Alokasi Blok

## Tujuan
Membangun allocator blok pertama di atas adapter penyimpanan Fase 297.

## Kemampuan
- Bitmap caller-owned untuk menandai blok kosong/terpakai.
- Reservasi blok awal untuk metadata/boot area.
- Alokasi first-fit dan pembebasan blok dengan validasi.
- Baca/tulis satu blok penuh melalui adapter Fase 297.
- Validasi ukuran bitmap, ukuran blok, kapasitas media, dan indeks.

## Pengujian
Workflow C11 strict + ASan/UBSan menguji alokasi berurutan, reservasi, baca/tulis, pembebasan, alokasi ulang, batas indeks, dan ukuran bitmap yang tidak cukup.

## Batasan
Bitmap masih berada di RAM dan belum dipulihkan setelah reboot. Belum ada superblock, jurnal, filesystem direktori, pemetaan nama/path, atau driver perangkat fisik. Modul ini fondasi alokasi, bukan klaim filesystem persisten siap pakai.
