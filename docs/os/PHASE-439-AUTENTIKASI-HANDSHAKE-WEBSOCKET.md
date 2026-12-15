# Fase 439 — Autentikasi handshake WebSocket Mobile dan server

## Perubahan
- Klien Mobile meminta tiket koneksi berumur pendek melalui `ambilTiketAutentikasi`; tiket tidak ditempelkan ke URL dan bukan refresh token.
- Mode `autentikasiWajib` pada klien mewajibkan penyedia tiket.
- Server memverifikasi tiket pada fase HTTP Upgrade, sebelum koneksi diterima.
- Jika `otentikasiWajib` aktif tanpa autentikator, server menolak handshake dengan HTTP 503.
- Jika autentikator tersedia, tiket wajib valid; kegagalan ditolak dengan HTTP 401.
- Tiket dibawa melalui subprotokol sementara `nusantara-auth.<tiket>`; server tidak memilih atau mengirim ulang subprotokol rahasia itu.
- Profil pengguna terverifikasi disimpan dan dipasang pada koneksi setelah upgrade.

## Kontrak backend
Backend harus menerbitkan tiket acak, sekali pakai, berumur pendek, terikat pada pengguna/sesi dan cakupan koneksi. Autentikator wajib memeriksa masa berlaku, penggunaan ulang, pencabutan, serta hak akses. Jangan memasukkan access token jangka panjang atau refresh token ke tiket. Gunakan WSS untuk jaringan non-lokal.

## Batas cakupan
Fase ini menyediakan kontrak tiket dan integrasi autentikator; belum menerbitkan tiket backend otomatis. Keamanan akhir bergantung pada implementasi autentikator/ticket store backend dan pengujian penerbitan/pencabutan tiket produksi.
