# Fase 477 — Pemulihan Worker Outbox setelah Failover

## Perubahan
`PemulihWorkerOutboxFailoverRealtime` mengatur siklus worker berulang. Factory `buatSiklus(generasi)` harus membangun client Redis, relay, dan worker baru serta mengambil lease baru. Ketika koneksi atau otoritas lama tidak lagi aman, `mulai(signal)` harus selesai atau gagal. Supervisor selalu menjalankan `berhenti()` sebelum membuat siklus berikutnya.

## Kebijakan
- Tidak ada dua siklus worker aktif bersamaan pada satu supervisor.
- Setiap generasi membuat adapter baru; token lease/fencing lama tidak dipakai ulang.
- Pembersihan selalu dilakukan, termasuk saat siklus gagal.
- Jeda pemulihan memakai exponential backoff dengan batas maksimum.
- Abort menghentikan loop dan mengakhiri siklus terakhir.

## Integrasi
Adapter konkret harus menghubungkan kehilangan koneksi Redis/Sentinel, kegagalan lease heartbeat, atau fencing rejection ke penyelesaian/rejection promise `mulai`. Setelah dibuat ulang, worker wajib mengambil lease baru dan menjalankan replay pending Redis Streams; jangan menganggap publish sebelum ACK exactly-once. Penerima tetap harus deduplikasi pesan berdasarkan ID/urutan.

## Batasan
Modul ini adalah supervisor lifecycle dan diuji dengan siklus terkontrol. Ia tidak mengimplementasikan penemuan primary Sentinel, autentikasi Redis, atau jaminan transaksi lintas failover. Factory/adaptor runtime bertanggung jawab atas detail tersebut. Semantik outbox tetap at-least-once, bukan exactly-once.
