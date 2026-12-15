# Phase 277 — Operasi Berkas Dasar Pengelola Berkas

## Hasil

Menyediakan lapisan metadata VFS sementara yang dibatasi hingga 128 entri. Operasi yang tersedia:

- Menambahkan metadata entri untuk inisialisasi/mount oleh pemanggil.
- Menyalin berkas dan mempertahankan ukuran metadata.
- Memindahkan berkas ke direktori lain.
- Mengganti nama berkas pada direktori yang sama.
- Menghapus berkas.

## Pengamanan

- Hanya menerima path absolut kanonis; menolak segmen `.`, `..`, garis miring terbalik, titik dua, dan karakter kontrol.
- Direktori induk wajib sudah terdaftar sebagai direktori.
- Tujuan tidak boleh sudah ada; tidak ada penimpaan diam-diam.
- Operasi berkas menolak sumber yang berupa direktori.
- Kapasitas tetap 128 entri; operasi gagal dengan status NO_SPACE jika penuh.
- Penghapusan direktori dan operasi rekursif belum didukung.

## Batasan penting

Ini **belum** melakukan I/O media penyimpanan. Konten berkas tidak disalin/dipindahkan pada blok disk; hanya metadata nama, jenis, dan ukuran yang dimanipulasi dalam tabel RAM. Belum ada driver blok, FAT, filesystem persisten, izin pengguna, journaling, atau integrasi klik UI. Karena itu, jangan menganggap berkas di disk atau Android benar-benar berubah.

## Validasi

Workflow GitHub Actions mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan AddressSanitizer/UndefinedBehaviorSanitizer, lalu menjalankan uji salin, pindah, ganti nama, hapus, path tidak sah, benturan nama, direktori induk hilang, dan kapasitas penuh. Status lulus hanya setelah workflow selesai hijau.
