# Fase 471 — Penjadwal Ruang WebSocket Cluster

## Tujuan
Menentukan node pemilik worker outbox untuk setiap ruang secara deterministik, dengan rendezvous hashing dan registry kesehatan node Fase 458.

## Perilaku
- Hanya node berstatus sehat, heartbeat masih berlaku, dan tidak dalam drain manual/otomatis yang menjadi kandidat.
- Rendezvous hashing memilih satu node per ruang; penambahan/penghapusan node membatasi perubahan penempatan pada ruang yang pemenangnya berubah.
- Setiap proses hanya memulai worker pada node lokal. Akuisisi lease Redis Fase 469 tetap menjadi otoritas eksklusif dan worker Fase 470 tetap mengelola heartbeat lease.
- Rekonsiliasi berkala menghentikan worker lokal ketika penempatan berpindah atau ruang dihapus.
- Jika lease belum tersedia, scheduler mencoba kembali pada siklus berikutnya; tidak menganggap ruang sudah aktif.
- Jika tidak ada node sehat, tidak ada worker baru yang dimulai.

## Batasan
Fase ini menyediakan keputusan penempatan dan orkestrasi worker lokal, bukan mekanisme remote RPC untuk memulai worker pada mesin lain. Setiap node harus menjalankan scheduler dengan konfigurasi identitas lokal yang sama-sama valid dan berbagi registry/lease Redis. Pengiriman pesan tetap at-least-once; tujuan harus menerapkan fencing token secara atomik seperti batasan Fase 470.

## Pengujian
`npm run test:realtime-room-scheduler-v471`.
