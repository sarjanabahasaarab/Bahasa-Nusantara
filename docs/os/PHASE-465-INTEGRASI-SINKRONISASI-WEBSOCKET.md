# Fase 465 — Integrasi sinkronisasi ke server WebSocket

## Protokol klien
Setelah handshake terautentikasi dan klien berhasil bergabung ke ruang, klien dapat mengirim pesan sistem `sinkronkan_ruang` dengan `data.ruang` (maksimum 100 ruang) dan `data.cursor` (cursor per ruang).

Server hanya menerima permintaan jika profil sesi sudah diverifikasi dan koneksi telah menjadi anggota setiap ruang yang diminta. Koordinator tetap menjalankan otorisasi ruang tambahan.

## Respons server
- `snapshot_ruang`: snapshot domain ruang untuk mengganti state yang terlalu lama.
- `pesan_realtime`: pesan replay atau event live yang tertahan, disertai `tahap` dan nomor urut.
- `sinkronisasi_selesai`: cursor akhir per ruang.
- `sinkronisasi_gagal`: kode kegagalan generik tanpa membocorkan detail internal.

## Konfigurasi
Sediakan `koordinatorSinkronisasiRealtime` pada konfigurasi `ServerWebSocketNUSANTARA`. Adaptor harus menyediakan jurnal, snapshot konsisten, otorisasi, dan subscription live yang watermark-nya linearizable. Keluaran dikaitkan ke koneksi peminta, bukan callback global bersama.

## Batasan
Ini mengintegrasikan protokol dan handler server, tetapi tidak membuat backend Redis/snapshot domain secara otomatis. Deployment harus memasang adaptor produksi yang sesuai dan menguji perilaku multi-node. Klien wajib melakukan `gabung_ruang` sebelum meminta sinkronisasi.

## Pengujian
`npm run test:realtime-websocket-snapshot-v465` menjalankan uji integrasi server dengan klien WebSocket, autentikasi handshake, otorisasi/keanggotaan ruang, replay, dan buffer live.
