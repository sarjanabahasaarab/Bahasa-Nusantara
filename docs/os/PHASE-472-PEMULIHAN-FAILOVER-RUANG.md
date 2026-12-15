# Fase 472 — Pemulihan dan Failover Ruang WebSocket

## Tujuan
Mengatur jeda pemulihan saat node pemilik sebelumnya kehilangan kesehatan, lalu mencoba mengambil lease dari Redis pada node yang dipilih scheduler Fase 471.

## Jaminan
- Heartbeat kedaluwarsa/drain/status tidak sehat menjadi sinyal kegagalan, bukan bukti bahwa lease sudah bebas.
- Grace period mengurangi perpindahan akibat gangguan singkat.
- Worker pengganti hanya berjalan jika `WorkerOutboxBerleaseRealtime.mulai` berhasil memperoleh lease Redis secara atomik.
- Lease lama tidak dihapus paksa. Token fencing baru diterbitkan oleh primitive lease setelah lease sebelumnya benar-benar tidak berlaku.
- Jika Redis menolak lease, failover dicoba ulang pada siklus berikutnya.
- Penempatan awal pada node lokal dapat dimulai tanpa menunggu grace period.

## Integrasi
Buat `PengendaliFailoverRuangRealtime` pada setiap node. Berikan `ambilPenempatan` dari `PenjadwalRuangClusterRealtime.rekonsiliasiSekali`, registry Redis, dan instance worker ber-lease lokal.

## Batasan
Failover hanya menjamin eksklusivitas lease; sistem tujuan tetap wajib memvalidasi fencing token secara atomik sebelum side effect. Grace period harus disetel sesuai TTL heartbeat dan latensi cluster. Belum ada pengalihan koneksi WebSocket aktif secara transparan.

## Pengujian
`npm run test:realtime-room-failover-v472`.
