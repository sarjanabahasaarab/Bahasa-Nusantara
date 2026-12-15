# Fase 443 — Validasi sesi utama dan pencabutan WebSocket lintas instance

## Perlindungan handshake
Setelah autentikator mengonsumsi tiket sekali pakai, server dapat menjalankan `pemeriksaSesiAktif(profil, tajuk)`. Jika pemeriksa dikonfigurasi, profil wajib memiliki `metadata.idSesi`; hasil selain `true`, metadata hilang, atau exception akan menolak handshake (fail-closed). Gunakan pemeriksa ini untuk memeriksa sesi utama pada penyimpanan autentikasi.

## Pencabutan lintas instance
`SaluranPencabutanSesiWebSocket` menetapkan kontrak `terbitkan` dan `berlangganan`. Setiap instance memanggil `server.ikutiPencabutanSesi(saluran)`. Penghubung sesi dapat diberi `siarkanPencabutanSesi: id => saluran.terbitkan(id)`; logout/rotasi menerbitkan pencabutan setelah penyimpanan tiket berhasil dicabut, lalu memutus koneksi lokal.

Implementasi Redis Pub/Sub harus menggunakan koneksi publisher dan subscriber terpisah, memvalidasi format ID sesi, memantau reconnect, dan memasang ulang langganan setelah reconnect. Pesan Pub/Sub bersifat sementara; karena itu pemeriksaan sesi utama pada handshake tetap wajib dan menjadi sumber kebenaran.

## Pengujian
`npm run test:realtime-session-live-revocation-v443` menguji validasi fail-closed dan kontrak penyiaran ke beberapa subscriber menggunakan bus uji. Pengujian ini tidak mengklaim Redis Pub/Sub nyata atau multi-node sudah tersertifikasi.
