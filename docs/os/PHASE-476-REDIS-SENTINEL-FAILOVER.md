# Fase 476 — Failover Redis Sentinel Primary–Replica

## Tujuan
Menguji topologi Redis sungguhan: satu primary, satu replica, dan tiga proses Sentinel dengan quorum dua. Uji mematikan primary secara mendadak dan memeriksa pemulihan lease serta fencing pada replica yang dipromosikan.

## Skenario otomatis
1. Menunggu replica tersambung dan Sentinel mengenali primary.
2. Mengambil lease lalu menjalankan `WAIT 1 5000` pada koneksi primary yang sama agar replica mengakui penulisan sebelumnya.
3. Menghentikan primary secara mendadak.
4. Menunggu ketiga Sentinel menyepakati replica sebagai primary baru.
5. Memastikan lease aktif tetap terbaca dan worker kedua tidak dapat mengambil lease yang sama.
6. Melepas lease, mengambil lease baru, dan memeriksa fencing token meningkat.

Jalankan dengan `npm run test:realtime-redis-sentinel-failover-v476`. Memerlukan `redis-server` (mode Sentinel) dan paket `redis@5`. Port dasar default 16476; dapat diubah melalui `NUSANTARA_REDIS_SENTINEL_BASE_PORT`. Port yang dipakai: base, base+1, dan base+4 sampai base+6.

## Batasan penting
`WAIT` mengonfirmasi bahwa replica telah menerima penulisan sebelumnya; ini bukan konsensus, bukan jaminan fsync disk pada replica, dan bukan jaminan linearizability. Redis Sentinel memakai replikasi asinkron sehingga kehilangan data, partisi jaringan, split-brain, atau promosi replica yang tertinggal tetap mungkin terjadi. Uji ini hanya memvalidasi jalur failover dengan replica yang telah mengakui penulisan; bukan sertifikasi ketahanan produksi.

Fencing tetap wajib ditegakkan secara atomik oleh sistem tujuan sebelum side effect. Jika aplikasi memerlukan jaminan fencing lintas failover yang tidak boleh mundur, gunakan otoritas token yang konsisten/kuorum atau penyimpanan durable terpisah; jangan mengandalkan Redis Sentinel saja.
