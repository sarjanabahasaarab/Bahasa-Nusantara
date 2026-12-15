# Fase 438 — Pengamanan ukuran dan format pesan WebSocket Mobile

## Perubahan
- Tambahkan konfigurasi `maxUkuranPesanByte`, default 1 MiB dan batas konfigurasi maksimum 16 MiB.
- Terapkan batas UTF-8 pada pesan masuk dan keluar sebelum diteruskan ke socket atau pendengar aplikasi.
- Tolak pesan masuk dengan UTF-8 tidak valid, payload Blob/tipe tidak dikenal, dan JSON rusak yang diawali objek/array.
- Pertahankan dukungan teks biasa dan JSON valid.
- Kegagalan serialisasi, ukuran berlebih, socket yang tidak tersedia, dan kegagalan pengiriman menghasilkan `false` atau penolakan tanpa mengklaim pesan terkirim.

## Pengujian
Suite networking mobile menambahkan pemeriksaan batas tepat, batas terlampaui, serialisasi gagal, JSON rusak, teks biasa, UTF-8 biner rusak, serta Blob yang tidak didukung.

## Batas cakupan
Batas ini berlaku pada klien `KlienWebSocketMobile` ini. Ini bukan pengganti batas ukuran di server, autentikasi pesan, pembatasan laju, validasi skema payload bisnis, atau pengujian koneksi perangkat/layanan produksi. Payload biner/Blob sengaja ditolak pada lapisan ini.
