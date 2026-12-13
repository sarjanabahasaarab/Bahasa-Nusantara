# Fase 450 — API Pusat Keamanan Perangkat

## Endpoint

- `GET /api/akun/keamanan/perangkat`: daftar perangkat aktif milik sesi pengguna yang terautentikasi.
- `DELETE /api/akun/keamanan/perangkat/:idPerangkat`: cabut semua sesi pada perangkat milik pengguna tersebut.
- `POST /api/akun/keamanan/perangkat/cabut-lainnya`: cabut semua sesi selain sesi yang sedang digunakan.

Respons daftar hanya mengirim metadata tampilan dan penanda `perangkatSaatIni`. ID sesi dan ID pengguna internal tidak pernah dikirim ke klien.

## Pemasangan aman

Gunakan `daftarkanRuteKeamananPerangkat(router, opsi)` pada RouterWeb aplikasi. `identifikasiSesi` wajib mengambil identitas dari autentikasi server yang otoritatif, bukan dari body, query, atau header identitas yang dikirim klien. Untuk POST dan DELETE, callback tersebut juga wajib memvalidasi token CSRF dan kebijakan asal (Origin/SameSite) sesuai mekanisme autentikasi aplikasi. Jika verifikasi gagal, kembalikan `null`; endpoint akan menolak permintaan.

`pengelola` harus memakai penyimpan sesi bersama dan callback pencabutan yang terhubung ke sumber autentikasi utama serta saluran pemutusan WebSocket lintas node. Jangan menganggap adapter memori sebagai penyimpanan produksi multi-node.

## Perilaku gagal

- Tidak ada sesi terverifikasi: HTTP 401.
- Penyimpanan/pencabutan gagal atau sebagian gagal: HTTP 503, tidak dilaporkan sebagai sukses.
- Sesi aktif saat ini dipertahankan pada endpoint cabut perangkat lain.
- Endpoint tidak menerima `idPengguna` atau `idSesi` dari payload pengguna.

## Pengujian

`npm run test:security-devices-api-v450`

Uji meliputi autentikasi, isolasi kepemilikan, minimisasi data, perlindungan CSRF melalui pemeriksa sesi, dan pencabutan sesi lain.
