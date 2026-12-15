# Fase 468 — Worker outbox otomatis per ruang

## Implementasi
`ManajerWorkerOutboxRealtime` mengelola satu worker per ruang pada proses Node:
- membuat relay dan menyiapkan consumer group;
- memproses beberapa batch dalam satu putaran;
- memakai jeda adaptif dan exponential backoff berbatas;
- mengisolasi callback observabilitas;
- mencegah worker lokal ganda untuk ruang yang sama;
- menyediakan penghentian satu worker atau seluruh worker melalui AbortSignal.

## Operasional multi-node
Setiap node harus menggunakan nama konsumen unik dan hanya menjalankan worker untuk ruang yang dialokasikan kepadanya. Jika beberapa node sengaja menjalankan worker pada consumer group ruang yang sama, Redis Streams membagi pekerjaan melalui pending entries; gunakan nama konsumen unik per proses. Penjadwalan kepemilikan ruang dan fencing lease lintas-node belum termasuk modul ini dan harus disediakan oleh supervisor/registry cluster sebelum menjalankan worker redundan.

## Batas jaminan
- Worker bersifat long-running dan perlu dikelola saat startup/shutdown server.
- Retry memakai exponential backoff terbatas, bukan jaminan pemulihan jika Redis permanen gagal.
- Outbox tetap at-least-once; konsumen Pub/Sub wajib deduplikasi.
- Pemantauan lag, pending entries, dead-letter policy, dan retensi stream perlu konfigurasi operasional.

## Pengujian
`npm run test:realtime-outbox-worker-v468`.
