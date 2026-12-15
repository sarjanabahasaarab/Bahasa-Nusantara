# Fase 498 — Operasi direktori VFS yang aman

## Perubahan
- Tambahkan `rmdir(path)` yang hanya menghapus direktori kosong.
- Tolak penghapusan root mount, berkas reguler, direktori non-kosong, dan target yang tidak ada.
- Validasi input jalur di batas VFS sebelum normalisasi: tipe string, karakter kontrol, panjang jalur 4096 byte, dan komponen 255 byte UTF-8.
- Validasi mode izin `mkdir` sebagai integer aman dalam rentang 0 sampai 0o7777.
- Pertahankan `unlink` untuk penghapusan entri yang memang ditujukan melalui API tersebut.
- Tambahkan pengujian regresi untuk pembuatan, penghapusan, parent yang tidak ada, direktori non-kosong, file-vs-directory, root, dan input tidak valid.

## Batasan
Operasi ini berlaku pada VFS/RamFS. Sinkronisasi ke disk dan pemulihan setelah restart memerlukan backend penyimpanan persisten yang terpisah.
