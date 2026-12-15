# Fase 464 — Sinkronisasi snapshot dan replay real-time

## Tujuan
Mengorkestrasi pemulihan ruang antar-perangkat setelah reconnect/handoff: otorisasi server, subscription live, watermark, replay atau snapshot, lalu pelepasan event tertahan.

## Alur
1. Prinsipal berasal dari sesi server terautentikasi, bukan payload klien.
2. Otorisasi diperiksa sebelum subscription dipasang.
3. Adaptor memasang subscription live dan mengembalikan watermark linearizable; event live ditampung selama sinkronisasi.
4. Jika jurnal melaporkan gap, snapshot otoritatif diambil sampai watermark.
5. Jika tidak ada gap, replay berurutan sampai watermark.
6. Buffer live dilepas sesudah replay/snapshot. Gap urutan menggagalkan sinkronisasi.
7. Subscription ditutup pada jalur sukses maupun gagal.

## Kontrak adaptor wajib
Adaptor langgani harus mengaktifkan subscription sebelum watermark dan memastikan semua event sesudah watermark masuk callback. Snapshot harus konsisten pada urutan yang diminta. Publisher, journal, subscription, dan snapshot harus memakai sumber urutan yang sama. Tanpa jaminan atomik ini, race condition tidak dapat dicegah oleh koordinator.

## Batasan
Maksimum 100 ruang per permintaan, 500 pesan per halaman, 5.000 pesan per ruang secara default. Ini adalah primitive orkestrasi dan kontrak adaptor, belum mengganti handler WebSocket produksi atau menyediakan snapshot domain chat/dokumen. Kegagalan sinkronisasi harus ditangani klien dengan mencoba ulang, bukan dianggap sukses.

## Pengujian
Jalankan `npm run test:realtime-snapshot-sync-v464`. Suite memeriksa replay, otorisasi, snapshot, dan buffer live. Integrasi Redis dan transport WebSocket nyata masih perlu diverifikasi di CI/deployment.
