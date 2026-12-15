# Fase 377 — Ketahanan Inventaris Aplikasi

## Perubahan
- Pembacaan inventaris memiliki batas waktu bawaan 15 detik; host yang macet tidak membuat halaman terus memuat.
- Batas waktu dapat diuji dengan nilai terkontrol dan ditolak bila tidak berada pada rentang 1–60.000 ms.
- Hasil permintaan lama tidak dapat menimpa hasil muat ulang yang lebih baru.
- Komponen membatalkan penerapan hasil ketika dilepas dari tampilan.
- Kegagalan tidak membocorkan pesan kesalahan internal host ke antarmuka.

## Batasan
Ini memperkuat pembacaan inventaris melalui jembatan host yang sudah tersedia. Ini tidak menambahkan enumerator aplikasi native untuk Windows, Linux, atau macOS; daftar tetap kosong jika host belum menyediakan API inventaris.

## Pengujian
`npx tsx pengujian/desktop/uji_inventaris_aplikasi_ketahanan_fase377.ts`
