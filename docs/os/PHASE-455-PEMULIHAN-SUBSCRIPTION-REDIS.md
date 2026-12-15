# Fase 455 — Pemulihan subscription Redis dan rekonsiliasi node

## Tujuan
Menangani lifecycle subscription saat koneksi Redis pulih dan membersihkan presence dari generasi proses lama ketika node dimulai ulang.

## Implementasi
- `buatPemulihSubscriptionRedis` memasang subscription awal, menerima sinyal kesiapan ulang dari adapter klien Redis, mencegah pemulihan paralel, dan melepas listener/subscription saat shutdown.
- Adapter Redis konkret wajib menghubungkan `SumberKesiapanRedis.saatSiap` ke event `ready`/reconnected milik klien yang dipakai. Kontrak ini sengaja tidak mengasumsikan perilaku semua pustaka Redis.
- `rekonsiliasiAwalNodeWebSocket` memperbarui lease node dengan identitas generasi proses baru sebelum menjalankan rekonsiliasi. Lease koneksi generasi lama dibuang oleh penyimpan presence; sesi pada koneksi yang masih tercatat untuk generasi baru diperiksa ulang ke otoritas autentikasi.
- Kegagalan pemeriksaan sesi diperlakukan tidak aktif (fail closed), lalu koneksi terkait diputus.

## Pemasangan
Buat `idInstans` baru setiap proses, gunakan TTL node yang lebih panjang daripada interval heartbeat, dan hubungkan event kesiapan klien Redis ke `saatSiap`. Panggil fungsi stop saat shutdown. Jalankan rekonsiliasi awal setelah klien Redis tersedia dan sebelum menerima trafik WebSocket.

## Batasan
- Pemulih ini menyediakan kontrak lifecycle; belum mengikat proyek pada satu library Redis atau mengklaim bootstrap produksi sudah memasangnya.
- Redis Pub/Sub tetap bersifat sementara. Pemeriksaan sesi pusat saat handshake/otorisasi tetap wajib.
- Uji memori menguji kontrak lifecycle dan rotasi generasi; integrasi Redis nyata dan pengujian end-to-end harus tetap dijalankan oleh GitHub Actions/deployment.
