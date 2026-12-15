# Fase 447 — pemulihan koneksi WebSocket

## Sasaran
Koneksi WebSocket bersifat sementara dan tidak dapat dipertahankan melewati restart proses/server. Klien harus membuat koneksi baru dan meminta tiket sekali pakai baru dari sesi autentikasi utama.

## Implementasi
- `PengelolaPemulihanWebSocket` mengelola siklus reconnect tanpa mengasumsikan soket lama masih hidup.
- Setiap percobaan meminta tiket baru melalui `terbitkanTiket`; tiket yang sudah dikonsumsi tidak pernah digunakan ulang.
- Kegagalan penerbitan tiket maupun gangguan jaringan memakai exponential backoff dengan batas maksimum dan jitter.
- Kode penutupan 4001 (sesi dicabut) dan 1008 (pelanggaran kebijakan/autentikasi) menghentikan retry dan mengubah status menjadi `perlu-login`.
- Batas retry mencegah loop tanpa akhir; aplikasi dapat meminta pengguna mencoba lagi dengan memanggil `mulai()` setelah pengelola berhenti.
- `hentikan()` membatalkan timer, melepas listener, dan menutup soket aktif.

## Penggunaan
Implementasi klien menyediakan adaptor `bukaKoneksi(tiket)` yang menyelesaikan Promise hanya setelah WebSocket terbuka dan mengembalikan objek dengan `saatTutup` serta `tutup`. Fungsi `terbitkanTiket` harus memanggil endpoint aplikasi yang memvalidasi ulang token sesi utama, lalu meminta tiket baru dari `PenghubungSesiTiketWebSocket.terbitkan`.

## Uji
```sh
npm run test:realtime-reconnect-v447
```

Tujuh uji deterministik mencakup restart dan tiket baru, pencabutan autentikasi, kegagalan penyimpanan tiket, backoff eksponensial, penghentian bersih, validasi jitter, dan race ketika pengelola dimulai ulang saat permintaan tiket sebelumnya belum selesai.

## Batas keamanan
Modul ini tidak memulihkan soket TCP lama atau menghidupkan kembali sesi yang telah dicabut. Ia hanya mencoba membuat koneksi baru dengan bukti autentikasi baru. Otoritas sesi tetap berada pada layanan autentikasi dan penyimpanan tiket server.
