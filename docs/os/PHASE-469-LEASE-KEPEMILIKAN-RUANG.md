# Fase 469 — Lease Kepemilikan Ruang Antar-Node

## Mekanisme
`LeaseKepemilikanRuangRedis` memakai skrip Lua atomik untuk:
- memperoleh lease ruang dengan TTL;
- menolak node lain selama lease masih aktif;
- memperbarui TTL hanya untuk pemilik dan fencing token yang cocok;
- memeriksa kepemilikan aktif;
- melepas lease hanya jika pemilik dan token cocok;
- menaikkan fencing token monotonik setiap kali lease baru diperoleh.

Kunci lease dan penghitung fencing memakai hash-tag SHA-256 ruang yang sama sehingga operasi berada pada Redis Cluster slot yang sama.

## Kontrak integrasi worker
Supervisor cluster perlu melakukan acquire sebelum memulai worker, memperbarui lease secara berkala sebelum TTL habis, dan menghentikan worker segera ketika renewal gagal. Worker harus memeriksa status lease sebelum mengambil pekerjaan baru.

**Fencing wajib diteruskan ke sistem tujuan.** Setiap penyimpanan/side effect yang mendukung fencing harus menolak token lebih kecil dari token tertinggi yang sudah diterima. Pemeriksaan lease sebelum operasi saja tidak menutup race antara pemeriksaan dan side effect; backend tujuan harus memvalidasi fencing token secara atomik dengan perubahan datanya.

## Batasan
Modul ini menyediakan primitive lease dan fencing, bukan scheduler pemilihan ruang atau loop heartbeat otomatis. Redis harus menggunakan primary yang konsisten dan konfigurasi persistensi/HA yang sesuai. Jika Redis kehilangan data penghitung fencing saat failover, jaminan monotonik lintas kehilangan data memerlukan penyimpanan epoch yang tahan failover.

## Pengujian
`npm run test:realtime-room-lease-v469`.
