# Fase 400 — Gerbang kesiapan keamanan operasi NAS

## Tujuan
Mencegah antarmuka menampilkan alur pemasangan atau penghapusan .NAS sebelum proses host membuktikan kesiapan kontrol keamanan yang diwajibkan.

## Implementasi
- Pemeriksaan status host memiliki batas waktu 5 detik.
- Memvalidasi versi API, metode NAS, metadata status, dan daftar alasan.
- Gerbang hanya terbuka bila host melaporkan pemilih berkas native, otorisasi administrator, direktori aplikasi terlindungi, trust store terlindungi, dan audit persisten siap.
- Ketiadaan API status, respons tidak valid, kontrol false, kegagalan, atau timeout selalu gagal tertutup.
- Antarmuka Pengaturan menyembunyikan kontrol pemasangan/penghapusan dan menampilkan alasan ketika host belum siap.
- Pengujian mencakup SSR, API hilang, kesiapan penuh, setiap kontrol yang gagal, versi tidak cocok, metadata tidak valid, dan exception.

## Batasan
- Fase ini tidak mengimplementasikan backend NAS di executable C/WebKitGTK Linux.
- Host Linux saat ini belum mengekspos nas dan status melalui bridge C; UI akan tetap mengunci operasi sampai integrasi host native dikerjakan pada fase berikutnya.
- Status host adalah prasyarat tampilan, bukan pengganti verifikasi ulang paket di host ketika operasi benar-benar dijalankan.

## Pengujian
Jalankan npm run test:desktop-nas-readiness-v400.
