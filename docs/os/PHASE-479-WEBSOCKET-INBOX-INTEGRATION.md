# Fase 479 — Integrasi inbox idempoten ke penerima WebSocket

## Perubahan

- Menambahkan kontrak `PenyimpanInboxPesanWebSocket` pada konfigurasi server.
- Menambahkan `idPesan` opsional pada envelope WebSocket.
- Jika `kotakMasukIdempotenRealtime` diaktifkan, semua frame `tipe: "event"` wajib datang dari sesi terautentikasi dan menyertakan ID pesan stabil.
- Server membentuk ruang deduplikasi berdasarkan identitas pengguna dan ruang pesan, sehingga ID yang sama milik dua pengguna tidak saling bertabrakan.
- Server mengklaim pesan sebelum menerbitkan `ws:pesan` melalui `BusPeristiwa.terbitkanKetat`, lalu menandai selesai dan mengirim ACK `pesan_diakui`.
- `terbitkanKetat` meneruskan kegagalan listener ke server; klaim dilepas agar retry dapat mencoba kembali. API `terbitkan` lama tetap mempertahankan perilaku isolasi galatnya.
- Retry pesan selesai mendapat status `duplikat`; pesan yang sedang diproses worker lain mendapat status `sedang_diproses`.
- Kegagalan listener membuat ACK gagal dan klaim dilepas; retry dengan ID yang sama dapat diproses kembali.
- Jika inbox tidak tersedia, server gagal tertutup untuk event idempoten dan meminta klien mencoba lagi dengan ID yang sama.

## Protokol klien

Klien menghasilkan satu ID stabil per tindakan pengguna, mempertahankan ID yang sama untuk seluruh retry, dan menunggu `pesan_diakui`. Status:
- `diterima`: event telah diterbitkan dan ledger inbox berhasil diselesaikan.
- `duplikat`: ID sudah selesai sebelumnya; jangan kirim ulang sebagai tindakan baru.
- `sedang_diproses`: klaim aktif; tunggu dan ulangi dengan ID yang sama bila ACK final tidak datang.
- `hasil_tidak_dapat_dikonfirmasi`: klaim tidak dapat diselesaikan; retry dengan ID sama dan pastikan handler/sink idempoten.
- `pesan_gagal`: proses inbox/penerbitan gagal; retry dengan ID yang sama.

## Batas jaminan

Redis inbox mengoordinasikan klaim dan status, tetapi event listener dapat melakukan efek samping pada sistem eksternal. Crash setelah efek samping dan sebelum `tandaiSelesai` masih dapat menyebabkan pemanggilan ulang setelah lease habis. Handler bisnis tetap wajib memakai `idPesan` sebagai idempotency key, atau menyatukan efek samping dan status inbox dalam transaksi atomik yang sama. Fitur ini tidak mengklaim exactly-once global.

## Pengujian

`npm run test:realtime-websocket-inbox-v479` menjalankan server WebSocket nyata dengan adapter inbox uji dan memeriksa ACK, retry duplikat lintas koneksi, isolasi pengguna, dan penolakan event tanpa ID stabil. Redis live tetap diuji oleh suite Fase 478.
