# Fase 440 — Penerbitan dan pencabutan tiket WebSocket

## Implementasi
- `PenyimpananTiketWebSocketSekaliPakai` menerbitkan rahasia opaque acak 256-bit (CSPRNG) dan menyimpan SHA-256-nya saja.
- Masa berlaku bawaan 30 detik, maksimum bawaan 120 detik; TTL dapat dipersempit dan batas kapasitas dapat dikonfigurasi.
- Validasi mengonsumsi tiket secara sinkron sebelum memeriksa cakupan dan sesi. Tiket salah cakupan/sesi ikut dikonsumsi agar tidak dapat dicoba ulang.
- Tiket terikat pada `idPengguna`, `idSesi`, dan `cakupan`.
- `cabutSesi` menghapus seluruh tiket sesi serta menolak penerbitan baru untuk sesi tersebut selama jendela TTL maksimum.
- Pembersihan kedaluwarsa berjalan pada operasi dan statistik; tidak memerlukan timer latar belakang.

## Integrasi backend
Backend harus memeriksa bahwa sesi masih aktif sebelum memanggil `terbitkan`. Adapter autentikator WebSocket dapat memanggil `validasiDanKonsumsi(token, { cakupan: 'ws:connect', idSesi })` setelah memperoleh identitas sesi yang dipercaya, lalu memetakan klaim ke profil WebSocket.

## Batas keamanan yang wajib dipahami
Implementasi ini adalah penyimpanan memori satu proses. Tiket tidak dibagikan antar worker/instance dan pencabutan tidak bertahan setelah proses restart. Jangan mengaktifkan deployment multi-instance dengan store ini. Untuk produksi terdistribusi, sediakan adapter Redis/DB dengan operasi consume atomik, TTL server-side, dan revokasi sesi bersama. Jangan mencatat tiket mentah ke log. Terbitkan tiket hanya setelah autentikasi utama dan pemeriksaan sesi aktif; gunakan WSS di luar jaringan lokal.

## Pengujian
Skrip `npm run test:realtime-ticket-v440` memeriksa tiket valid, penggunaan ulang, TTL, cakupan, sesi salah, pencabutan, konsumsi bersamaan, hash-only storage, dan batas kapasitas.
