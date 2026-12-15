# Fase 375 — Semantik baca/tulis mode append pada VFS

## Masalah
Validasi QEMU/kernel menemukan regresi pada `uji_vfs_capabilities.ts`: descriptor mode append memulai offset baca di EOF, sehingga operasi baca yang diharapkan gagal secara semantik.

## Perbaikan
- Descriptor mode append kini memulai posisi baca dari offset nol.
- Setiap operasi tulis pada mode append menghitung ulang ukuran berkas dan menulis tepat di EOF, terlepas dari posisi hasil seek atau baca.
- Pengujian mencakup pembacaan awal, seek kembali ke awal, penulisan append, dan verifikasi bahwa isi lama tidak tertimpa.

## Batasan
Ini memperbaiki semantik VFS TypeScript yang diuji pada runtime. Ini bukan klaim bahwa jalur filesystem native kernel sudah lengkap.
