# Fase 411 — Verifikasi manifest dan ikatan integritas paket

- Manifest wajib berupa JSON `NUSANTARA-PACKAGE-MANIFEST-V1` dengan `sha256`, `ukuranByte`, `penerbitId`, dan `kunciId`.
- Tanda tangan Ed25519 detached memverifikasi byte manifest persis seperti berkas aslinya; manifest tidak dinormalisasi atau diserialisasi ulang.
- SHA-256 dihitung ulang dari byte paket yang diterima native, lalu dibandingkan dengan hash dan ukuran pada manifest.
- Batas ukuran manifest 1 MiB dan paket 4 GiB; ID penerbit/kunci dibatasi karakter ASCII alfanumerik, titik, garis bawah, dan tanda hubung.
- Pemeriksaan menolak format, JSON, tanda tangan, ukuran, atau hash yang tidak cocok.

## Batas keamanan

Fungsi ini menerima kunci publik sebagai argumen. Pemanggil wajib mengambilnya dari trust store native yang sudah diaudit; modul ini sendiri belum melakukan pencarian `kunciId` pada direktori trust store, belum menerapkan status pencabutan/masa berlaku penerbit, dan belum dihubungkan ke bridge NAS atau alur pemilihan berkas. Karena itu hasil pengujian modul **bukan** izin memasang paket. Pemasangan dan penghapusan tetap terkunci sampai integrasi trust store, otorisasi administrator, audit persisten, direktori target terlindungi, serta rollback selesai.
