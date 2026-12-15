# Fase 461 — Klien handoff reconnect WebSocket

## Perilaku
- Klien menerima event `reconnect_diperlukan` dari koneksi WebSocket yang telah terautentikasi.
- Instruksi divalidasi: versi, ID node, tiket 256-bit hex, waktu kedaluwarsa, dan alamat tujuan.
- Alamat tujuan harus menggunakan `wss://`, tanpa kredensial URL, query, atau fragmen.
- Tiket dipakai satu kali pada subprotokol `nusantara-auth.<tiket>`; klien tidak mencoba ulang tiket yang sama.
- Koneksi lama dipertahankan selama handshake baru berlangsung. Koneksi lama hanya ditutup setelah callback `bukaKoneksi` berhasil mengembalikan koneksi terbuka.
- Jika handoff gagal, koneksi lama tetap menjadi koneksi aktif. Pengendali dapat menerima instruksi baru dengan tiket baru.

## Integrasi klien
Buat `PengelolaHandoffReconnectWebSocket` dengan koneksi aktif dan adapter pembuka WebSocket milik platform (browser, Android, atau desktop). Teruskan objek pesan sistem ke `tanganiInstruksi()`. Adapter `bukaKoneksi` harus menyelesaikan promise hanya pada event WebSocket `open`, dan menolak pada `error` atau timeout.

## Batasan
Modul ini tidak memindahkan state aplikasi, room subscription, atau pesan yang sedang diproses. Setelah koneksi baru terbuka, aplikasi harus melakukan sinkronisasi ulang state/room melalui protokol aplikasi. Server tetap bertanggung jawab mengonsumsi tiket sekali pakai dan memeriksa sesi utama.
