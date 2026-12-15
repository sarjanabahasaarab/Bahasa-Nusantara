# Fase 481 — Integrasi outbox dengan transport WebSocket

## Tujuan

Menghubungkan `KotakKeluarPesanWebSocket` dari Fase 480 dengan transport socket nyata tanpa mengikat modul antrean ke browser, Android, atau desktop tertentu.

## Alur integrasi

1. Host membuat `KotakKeluarPesanWebSocket` dengan adapter penyimpanan persisten dan pembuat ID pesan.
2. Host membuat `PenghubungOutboxTransportWebSocket`.
3. Setelah setiap handshake berhasil, callback `bukaKoneksi` pada pengelola reconnect memanggil `penghubung.pasang(identitasPengguna, transport)`.
4. Penghubung mengirim seluruh antrean milik identitas aktif. Setiap frame memakai `tipe: "event"`, `idPesan`, `acara`, `ruang`, dan `data`.
5. Frame server `tipe: "sistem", acara: "pesan_diakui"` diteruskan ke outbox. ACK final `diterima` atau `duplikat` menghapus item yang cocok.
6. Saat socket ditutup, listener dilepas. Ketika reconnect berhasil, host memasang transport baru dan antrean dikirim ulang memakai ID yang sama.

## API utama

- `pasang(identitasPengguna, transport)`: pasang koneksi yang baru terbuka; otomatis meminta flush.
- `kirimBaru({ identitasPengguna, acara, ruang, data })`: simpan dahulu ke outbox, kemudian kirim jika koneksi aktif.
- `flush()`: kirim ulang semua pesan tertunda milik identitas yang sedang aktif.
- `lepasTransport()`: lepaskan listener dan identitas transport; wajib dipanggil saat logout atau sesi diganti.

Transport host harus menyediakan `siap()`, `kirim(frame)`, `saatPesan(handler)`, dan `saatTutup(handler)`. Adapter browser/native cukup membungkus API WebSocket masing-masing.

## Keamanan dan jaminan

- Pesan ditulis ke penyimpanan sebelum transport mengirim frame.
- Pengiriman frame bukan bukti pesan sudah diproses server; item tetap ada sampai ACK final cocok.
- Pergantian akun tidak boleh memakai antrean akun lama. Host wajib memanggil `lepasTransport()` saat logout/pergantian sesi dan menyediakan identitas yang telah diverifikasi.
- Penghubung ini tidak menyimpan kredensial atau tiket WebSocket.
- Status ACK belum final dan pesan gagal tetap tertunda.
- Jaminan tahan-restart tetap bergantung pada adapter persisten Fase 480 dan handler server idempoten; ini bukan exactly-once global.

## Pengujian

`npm run test:realtime-websocket-outbox-transport-v481` menguji pembentukan frame, putus sebelum ACK, pengiriman ulang dengan ID stabil setelah reconnect, pemrosesan ACK, dan isolasi akun.
