# Fase 486 — Pembatas Outbox Berdasarkan Sesi Aktif

## Tujuan
Mencegah kode klien meminta daftar, menyimpan, atau menghapus antrean milik akun lain dengan membungkus adapter outbox memakai identitas sesi autentikasi yang sedang aktif.

## Implementasi
- `PenyimpananOutboxTerikatSesi` memeriksa identitas sesi sebelum setiap operasi.
- Operasi ditolak bila sesi tidak tersedia atau identitas akun tidak cocok.
- Hasil daftar difilter kembali untuk identitas yang diminta.
- Perubahan akun di antara operasi langsung memengaruhi otorisasi operasi berikutnya.

## Pengujian
`npm run test:realtime-websocket-outbox-session-v486`

## Batas keamanan
Pembatas ini adalah lapisan sisi klien, bukan batas keamanan final. Host Android/Desktop wajib mengambil identitas dari sesi autentikasi native yang tervalidasi, memverifikasi otorisasi pada setiap panggilan SQLite, dan tidak mempercayai `identitasPengguna` yang dikirim renderer. Jangan menganggap wrapper ini menggantikan validasi host. Kredensial dan token tidak boleh disimpan di payload outbox.

## Batasan
Fase ini belum memasang provider sesi ke MainActivity Android atau host WebKit Desktop. Integrasi tersebut baru aman dilakukan setelah kedua host memiliki sumber identitas sesi terautentikasi yang otoritatif.
