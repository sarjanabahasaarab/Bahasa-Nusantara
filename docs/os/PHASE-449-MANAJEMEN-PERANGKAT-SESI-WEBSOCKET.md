# Fase 449 — Manajemen Perangkat dan Sesi WebSocket

## Tujuan

Memberi pengguna daftar perangkat yang pernah membuka sesi, menampilkan platform dan waktu aktivitas, serta mencabut satu perangkat atau semua perangkat lain. Setiap record diikat ke ID pengguna dan ID sesi yang berasal dari autentikasi terverifikasi di sisi server.

## Model dan penyimpanan

- Record memuat ID perangkat aplikasi, ID sesi, ID pengguna, nama tampilan perangkat, platform, versi aplikasi opsional, waktu dibuat, aktivitas terakhir, dan kedaluwarsa.
- Platform yang dikenali: NUSANTARA, Android, iOS, Windows, macOS, Linux, Web, dan lainnya.
- `PenyimpanPerangkatSesiMemori` untuk pengujian/satu proses.
- `PenyimpanPerangkatSesiRedis` menggunakan hash Redis dan Lua untuk simpan/hapus atomik; key menggunakan hash-tag agar berada pada slot cluster yang sama.
- Masa berlaku default 30 hari; konfigurasi dibatasi 1 menit sampai 365 hari.

## Integrasi server

1. Setelah autentikasi tiket/sesi berhasil, ambil `idPengguna` dan `idSesi` dari profil yang sudah diverifikasi server. Jangan mengambil identitas tersebut dari payload perangkat.
2. Buat ID perangkat aplikasi yang stabil untuk instalasi aplikasi (bukan fingerprint perangkat atau nomor identitas sensitif).
3. Panggil `daftarkan(sesiTerverifikasi, metadataPerangkat)` pada login/handshake perangkat.
4. Untuk halaman keamanan akun, panggil `daftarPerangkat(sesiTerverifikasi)`. Hasil hanya berisi perangkat milik pengguna tersebut dan lease yang masih berlaku.
5. Untuk logout jarak jauh, panggil `cabutPerangkat` atau `cabutSemuaPerangkat`. Callback `cabutSesi` harus mencabut sesi di sumber autentikasi otoritatif; `putusSesi` menghubungkan ke pemutusan koneksi lokal atau publikasi saluran pencabutan Redis fase 443–446.

## Urutan pencabutan

Sesi dicabut terlebih dahulu melalui sumber autentikasi. Setelah itu koneksi diputus, lalu record perangkat dihapus. Jika pencabutan otoritatif gagal, record dipertahankan dan hasil dihitung sebagai gagal. Untuk integrasi multi-node, callback `putusSesi` perlu memublikasikan ID sesi ke saluran bersama agar semua server memutus koneksi masing-masing.

## Batasan

- Modul ini menyediakan layanan dan penyimpanan; belum membuat endpoint HTTP/UI pengaturan keamanan secara otomatis.
- ID perangkat bukan bukti autentikasi. Seluruh operasi tetap harus dilakukan dalam konteks sesi pengguna yang terverifikasi.
- Metadata nama/platform/versi adalah label yang tidak tepercaya dan tidak boleh dipakai untuk keputusan otorisasi.
- Redis menyimpan metadata sesi; otorisasi tetap berada pada layanan autentikasi utama.
- Cabut semua perangkat secara default mempertahankan sesi yang sedang digunakan, agar pengguna tidak langsung terkunci dari akunnya.

## Pengujian

`npm run test:realtime-device-sessions-v449`

Delapan skenario mencakup registrasi, isolasi kepemilikan, lease kedaluwarsa, pencabutan perangkat, kegagalan pencabutan, pengecualian sesi saat ini, adapter Redis, dan validasi masukan. Adapter Redis diuji dengan klien tiruan; uji Redis sungguhan tetap terpisah.
