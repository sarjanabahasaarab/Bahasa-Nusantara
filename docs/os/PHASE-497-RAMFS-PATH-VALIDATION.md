# Fase 497 — Validasi nama dan jalur RamFS

## Perubahan
- Menolak jalur kosong dan nilai yang bukan string pada batas filesystem.
- Menolak karakter kontrol ASCII, termasuk NUL dan DEL.
- Membatasi panjang jalur hingga 4096 byte UTF-8.
- Membatasi setiap komponen nama hingga 255 byte UTF-8.
- Menerapkan validasi konsisten pada lookup, stat, create, read, write, truncate, rename, remove, dan readdir.
- Menambahkan pengujian regresi untuk karakter kontrol, komponen terlalu panjang, jalur terlalu panjang, dan nama multibyte UTF-8.

## Catatan kompatibilitas
Nama dihitung dalam byte UTF-8, bukan jumlah code point. Karakter Unicode tetap didukung selama memenuhi batas byte. Pemrosesan `.` dan `..` tetap dilakukan oleh normalisasi jalur yang sudah ada; fase ini tidak menggantikan pemeriksaan kapabilitas VFS.

## Batasan
Ini adalah validasi pada RamFS. Backend filesystem native dan perangkat penyimpanan persisten tetap memerlukan pengujian integrasi tersendiri.
