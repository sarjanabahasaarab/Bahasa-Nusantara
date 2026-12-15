# Fase 300 — Persistensi Bitmap Pengelola Berkas

## Tujuan
Menyimpan peta blok terpakai pada area bitmap yang ditunjuk superblock agar status alokasi dapat dipulihkan setelah restart.

## Fitur
- Menulis bitmap ke area blok yang ditentukan superblock.
- Memuat bitmap kembali ke memori setelah volume di-mount.
- Memastikan blok sistem awal dan blok bitmap sendiri tetap ditandai terpakai.
- Menggunakan buffer sementara milik pemanggil, tanpa alokasi heap.
- Meminta flush setelah seluruh blok bitmap ditulis.
- Memeriksa kapasitas buffer, tata letak volume, dan kegagalan I/O.

## Batasan
Belum ada jurnal transaksi atau atomic commit. Kegagalan daya ketika bitmap sedang ditulis dapat meninggalkan bitmap parsial. Belum ada integrasi otomatis ke seluruh operasi File Manager, filesystem direktori, atau driver perangkat fisik.
