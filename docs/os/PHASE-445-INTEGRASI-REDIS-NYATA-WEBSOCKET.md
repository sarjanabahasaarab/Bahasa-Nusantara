# Fase 445 — integrasi Redis nyata dan pemulihan subscription

## Cakupan
Pengujian integrasi menjalankan proses `redis-server` lokal dan dua koneksi node-redis v5 terpisah (publisher/subscriber). Uji mengirim pencabutan, menghentikan Redis, menjalankan Redis kembali pada port yang sama, menunggu kedua client siap, lalu memastikan subscription aktif kembali dan pesan kedua diterima.

## Menjalankan
Lingkungan harus menyediakan Node.js 22+, dependensi proyek, paket `redis@^5`, dan executable `redis-server`.

```sh
npm install --no-save --package-lock=false redis@^5
npm run test:realtime-redis-live-v445
```

Workflow khusus `.github/workflows/realtime-redis-integration.yml` memasang Redis dan menjalankan tes ini pada PR/push yang menyentuh realtime, tes, workflow, atau manifest dependensi.

## Batas jaminan
Tes memverifikasi perilaku reconnect dan resubscribe node-redis pada restart Redis tunggal. Redis Pub/Sub tetap tidak menyimpan pesan saat subscriber offline. Pemeriksaan sesi otoritatif di handshake tetap wajib. Untuk memastikan koneksi WebSocket lama yang melewatkan event saat offline diputus, node harus menjalankan validasi sesi berkala atau membaca status sesi utama; reconnect Pub/Sub saja tidak dapat memutar ulang event yang hilang.

## Status bukti
Tes belum dianggap lulus sampai workflow GitHub menjalankannya pada Redis sungguhan. Ketergantungan Redis ditambahkan sementara pada runner CI, bukan ke dependensi runtime proyek.
