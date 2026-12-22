# Fase 529 — Penguatan batas input VFS inti

## Perubahan
- VFS inti hanya menerima jalur absolut.
- Tolak traversal `..`, separator backslash, karakter kontrol, DEL, dan NUL sebelum normalisasi.
- Terapkan batas 4096 byte per jalur dan 255 byte per segmen UTF-8.
- Terapkan batas operasi baca/tulis 1 MiB dan validasi tipe `Uint8Array`.
- Tolak mode `seek` yang tidak dikenal.
- Tolak prefix mount yang tidak aman.

## Pengujian
Regresi ditambahkan ke `pengujian/os/uji_vfs_capabilities.ts`, yang sudah menjadi bagian dari rangkaian `test` dan `test:phase1-50`. Pengujian mencakup input berbahaya pada `resolve` dan `mount`, batas byte, serta batas operasi descriptor secara langsung pada VFS inti.

## Batas klaim
Perubahan ini menguatkan implementasi VFS TypeScript. Ini belum membuktikan enforcement yang sama pada filesystem native Ring 0, driver blok, perangkat penyimpanan fisik, atau semua jalur syscall perangkat keras. Komposisi kernel native tetap harus menerapkan validasi dan otorisasi sebelum mengakses backend.
