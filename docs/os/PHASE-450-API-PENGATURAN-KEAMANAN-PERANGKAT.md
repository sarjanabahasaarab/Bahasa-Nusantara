# Fase 450 — API dan Pusat Pengaturan Keamanan Perangkat

## Hasil implementasi

- `HostManajemenPerangkat` menjadi adaptor aman di atas pengelola sesi WebSocket fase 449.
- Resolver `identitasTerverifikasi` hanya disediakan oleh host autentikasi. Metode renderer tidak menerima `idPengguna` atau `idSesi`.
- Data publik hanya memuat nama perangkat, platform, versi aplikasi, waktu, ID perangkat aplikasi, dan penanda perangkat saat ini. ID sesi dan ID pengguna tidak dikirim ke UI.
- Metode Host API yang diizinkan: `keamanan.daftar`, `keamanan.cabutPerangkat`, dan `keamanan.cabutPerangkatLain`.
- Router Host API tetap memakai daftar metode eksplisit; metode arbitrer dan ID perangkat dengan karakter tidak valid ditolak.
- Pusat Pengaturan menampilkan daftar perangkat, aktivitas terakhir, tombol pencabutan per perangkat, serta pencabutan seluruh perangkat lain dengan konfirmasi.

## Kontrak integrasi host

Host autentikasi membuat `HostManajemenPerangkat` dengan:
1. instance `PengelolaPerangkatSesiWebSocket` yang sudah memakai penyimpan dan pencabut sesi otoritatif;
2. `identitasTerverifikasi()` yang mengambil identitas dari konteks sesi login aktif yang telah diverifikasi server/host.

Kemudian masukkan layanan tersebut ke komposisi `buatHostAPIv1({ keamanan })` dan pasang API melalui bootstrap host tepercaya. Jangan membuat resolver identitas dari argumen renderer, local storage, atau metadata perangkat. Untuk multi-node, callback pencabutan sesi tetap harus terhubung ke sumber autentikasi dan saluran Redis fase 443–446.

## Batasan penting

Fase ini menyediakan API Host v1/RPC untuk aplikasi desktop, bukan endpoint HTTP REST mandiri. Repositori belum memiliki satu server HTTP akun yang dapat dihubungkan dengan penyedia autentikasi otoritatif lintas deployment. Integrasi produksi memerlukan host untuk memasang resolver sesi dan callback pencabutan yang benar; tanpa itu panel menampilkan layanan tidak tersedia dan tidak mengklaim keamanan aktif. API tidak dapat mencabut sesi di penyedia autentikasi yang belum dihubungkan.

## Pengujian

Jalankan `npm run test:host-device-security-v450`.

Pengujian mencakup isolasi akun, penandaan sesi saat ini, penyamaran ID sesi/pengguna, validasi ID perangkat, pencabutan sesi lain sambil mempertahankan sesi saat ini, resolver identitas host, kegagalan tertutup tanpa sesi, kapabilitas API, dan penolakan metode bebas.
