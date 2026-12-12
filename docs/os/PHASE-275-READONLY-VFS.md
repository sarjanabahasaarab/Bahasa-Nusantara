# Phase 275 — VFS baca-saja untuk Pengelola Berkas

## Hasil
- Menambahkan adapter VFS berbasis tabel entri yang disediakan pemanggil.
- Menampilkan anak langsung sebuah direktori sebagai nama, jenis, dan ukuran berkas.
- Validasi path absolut kanonis; menolak segmen kosong, pemisah terlarang, dan traversal seperti `/../`.
- Menolak nama anak duplikat, tipe entri tidak dikenal, dan ukuran direktori nonnol.
- API dibatasi kapasitas dan tidak mengalokasikan memori dinamis.

## Batasan penting
Ini belum membaca disk, partisi, FAT, atau media Android/PC. Tabel entri masih disediakan oleh pemanggil dan tidak persisten. Belum dihubungkan ke scene renderer/input dispatcher. Operasi tulis, rename, hapus, dan navigasi UI belum tersedia. Integrasi block-device dan filesystem persisten menjadi pekerjaan lanjutan.

## Validasi
Workflow GitHub Actions mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan AddressSanitizer/UndefinedBehaviorSanitizer, lalu menguji root listing, subdirektori, ukuran berkas, path traversal, kapasitas buffer, serta duplikasi.
