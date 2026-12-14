# Fase 462 — Sinkronisasi konteks setelah handoff WebSocket

## Tujuan
Koneksi WebSocket baru tidak boleh menggantikan koneksi lama hanya karena transport sudah terbuka. Aplikasi harus lebih dahulu memulihkan ruang yang diikuti dan menyelesaikan sinkronisasi snapshot/replay pada node tujuan.

## Kontrak klien
- `ambilKonteks` mengambil daftar ruang lokal yang sebelumnya diikuti dan nomor urut pesan terakhir yang sudah diakui.
- `pulihkanKonteks` mengirim permintaan pemulihan melalui koneksi baru. Adaptor transport wajib menyelesaikan callback ini dengan `true` hanya setelah server mengautentikasi koneksi, mengotorisasi ulang setiap ruang berdasarkan sesi server, memulihkan subscription, dan mengakui snapshot/replay sampai titik sinkron.
- Identitas pengguna tidak pernah diterima dari konteks klien; server wajib mengambil identitas dari sesi koneksi yang telah diautentikasi.
- Daftar ruang dibatasi 100 entri, dinormalisasi dan dideduplikasi; nomor urut harus bilangan aman non-negatif.
- Batas waktu sinkronisasi bawaan 8 detik, dapat dikonfigurasi 100–60.000 ms.
- Jika konteks invalid, server menolak, atau sinkronisasi timeout, koneksi baru ditutup dan koneksi lama tetap aktif. Socket lama hanya dilepas setelah pengakuan sinkronisasi.

## Batas implementasi
Fase ini menyediakan orkestrasi dan kontrak klien yang aman. Adapter protokol aplikasi harus mengimplementasikan pertukaran pesan pemulihan dan acknowledgement server yang otoritatif; keberhasilan TCP/WebSocket `open` saja tidak dianggap sinkronisasi. Pemulihan pesan hanya dapat menjamin gap replay bila server menyediakan log/sequence yang persisten.

## Pengujian
Jalankan `npm run test:realtime-handoff-sync-v462`. Workflow Redis WebSocket menjalankan pengujian ini sebelum suite handoff sebelumnya.
