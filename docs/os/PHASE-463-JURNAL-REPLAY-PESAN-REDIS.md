# Fase 463 — Jurnal pesan dan replay gap antar-node

## Tujuan
Menyediakan jurnal pesan Redis per ruang dengan nomor urut monotonik, replay setelah cursor terakhir yang diakui, dan penanda gap ketika riwayat yang diminta sudah lebih tua daripada data yang masih tersimpan.

## Implementasi
- `JurnalReplayPesanRealtimeRedis` menyimpan pesan dan counter urutan per ruang.
- Operasi tambah memakai Lua atomik: pemeriksaan ID duplikat, kenaikan urutan, append, trim kapasitas, dan TTL.
- Kunci data dan counter menggunakan hash-tag yang sama agar kompatibel dengan Redis Cluster.
- Replay mengembalikan rentang urutan, daftar pesan setelah cursor, dan `adaGap` jika cursor mendahului pesan tertua yang masih tersedia.
- Batas default: 1.000 pesan per ruang, TTL 1 jam, muatan 64 KiB, replay maksimal 500 pesan per panggilan. Semua batas dapat dikonfigurasi dengan rentang aman.

## Semantik dan batasan
- Urutan dijamin per ruang, bukan urutan global antar-ruang.
- ID pesan yang masih berada dalam jendela jurnal mencegah append duplikat. Setelah pesan terpotong karena kapasitas/TTL, jaminan deduplikasi lama tidak berlaku; produsen sebaiknya menggunakan ID unik dan retry terbatas.
- Jika `adaGap=true`, klien harus meminta snapshot otoritatif baru lalu melanjutkan replay dari cursor snapshot. Jangan menganggap replay parsial sebagai riwayat lengkap.
- Modul ini menyediakan penyimpanan/replay; integrasi publisher, acknowledgement klien, otorisasi keanggotaan ruang, dan pemicu snapshot harus dipasang oleh adaptor layanan. Identitas pengguna tidak disimpulkan dari payload pesan.
- Redis harus dikonfigurasi dengan kebijakan persistensi dan failover yang sesuai kebutuhan kehilangan data; Redis Pub/Sub sendiri bukan jurnal persisten.

## Pengujian
Jalankan `npm run test:realtime-message-replay-v463`. Suite ini memeriksa kontrak adapter, validasi, urutan, replay, penanda gap, dan penempatan kunci Redis Cluster menggunakan eksekutor Redis tiruan. Uji integrasi Redis sungguhan tetap diperlukan untuk memverifikasi skrip Lua pada deployment.
