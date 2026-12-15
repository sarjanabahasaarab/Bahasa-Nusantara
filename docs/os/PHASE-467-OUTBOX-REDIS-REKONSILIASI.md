# Fase 467 — Outbox Redis dan rekonsiliasi publikasi

## Perubahan
Jurnal Redis Fase 463 sekarang menulis dua artefak dalam satu skrip Lua: rekaman replay dan entri Redis Stream outbox. Kedua kunci memakai hash-tag ruang yang sama sehingga operasi atomik berlaku pada Redis Cluster slot yang sama.

Relay `RelayOutboxRealtimeRedis` memakai consumer group:
- `XGROUP CREATE` menyiapkan grup;
- `XAUTOCLAIM` mengambil kembali pesan pending yang idle;
- `XREADGROUP` membaca pesan baru;
- publish ke Pub/Sub dilakukan sebelum `XACK`;
- kegagalan publish tidak di-ACK sehingga dapat dicoba ulang.

## Jaminan dan batas
- Append jurnal + outbox atomik di Redis.
- Relay memberi semantik at-least-once, bukan exactly-once.
- Crash setelah publish berhasil tetapi sebelum XACK dapat menghasilkan publikasi duplikat.
- Konsumen harus deduplikasi berdasarkan ID pesan atau pasangan ruang/urutan.
- Gunakan Redis persistence (AOF/RDB), kebijakan retensi stream, monitoring pending entries, dan consumer group yang konsisten.
- Outbox saat ini memerlukan adaptor Redis yang mendukung perintah Streams dan respons RESP2 array untuk XREADGROUP/XAUTOCLAIM.
- Relay dibuat per ruang agar stream outbox dan jurnal pesan memakai hash-tag Redis Cluster yang sama. Jalankan satu relay per ruang yang aktif; consumer group dapat memiliki beberapa consumer untuk ruang tersebut.

## Urutan integrasi
1. Panggil `JurnalReplayPesanRealtimeRedis.tambah`; operasi ini menulis replay dan outbox secara atomik.
2. Jalankan `RelayOutboxRealtimeRedis.siapkan()` sekali saat bootstrap.
3. Jalankan `prosesBatch()` berkala dari worker terkelola.
4. Setelah publish sukses, relay melakukan ACK. Jika gagal, pending entry tetap tersedia untuk reclaim.

## Pengujian
`npm run test:realtime-outbox-v467`.
