# Phase 276 — Navigasi Folder Pengelola Berkas

## Hasil
- Menambahkan state navigasi dengan riwayat terbatas.
- Membuka subfolder berdasarkan entri direktori dari VFS Phase 275.
- Mendukung kembali dan maju, termasuk penghapusan riwayat maju setelah membuka lokasi baru.
- Menolak membuka berkas sebagai folder, nama anak yang tidak valid, dan lokasi yang tidak ditemukan.
- Memvalidasi ulang lokasi riwayat terhadap tabel VFS sebelum berpindah.

## Batasan
Navigasi ini berupa mesin status C dan belum terhubung ke tombol/klik scene ARM64. Data direktori masih berasal dari tabel VFS sementara Phase 275; belum ada disk/partisi/FAT atau penyimpanan persisten. Batas maksimum 128 entri per operasi dan 16 lokasi riwayat.

## Validasi
Workflow Actions mengompilasi C11 dengan peringatan ketat dan AddressSanitizer/UndefinedBehaviorSanitizer. Uji mencakup buka folder bertingkat, kembali, maju, cabang riwayat baru, file bukan direktori, path traversal, dan lokasi awal bukan direktori.
