# Fase 448 — Kehadiran Node dan Rekonsiliasi WebSocket Lintas Server

## Tujuan

Menyediakan catatan kehadiran server dan koneksi WebSocket yang konsisten ketika NUSANTARA OS dijalankan pada beberapa proses/server. Catatan ini membantu menemukan node yang tidak lagi memperbarui heartbeat dan membuang entri koneksi yang sudah tidak sah.

## Model data

- **ID node** mengidentifikasi server logis.
- **ID instans** wajib baru pada setiap proses server dimulai. Kombinasi ID node + ID instans mencegah koneksi dari proses lama dianggap hidup kembali setelah restart.
- **ID sesi** mengelompokkan koneksi milik sesi autentikasi.
- **ID koneksi** membedakan beberapa perangkat/tab/koneksi untuk sesi yang sama.
- Lease node dan lease koneksi memiliki waktu kedaluwarsa masing-masing.

## Penyimpanan

- `PenyimpanKehadiranWebSocketMemori` untuk pengujian dan penggunaan satu proses.
- `PenyimpanKehadiranWebSocketRedis` untuk deployment multi-server dengan node-redis v4/v5 melalui kontrak `eval(script, { keys, arguments })`.
- Seluruh kunci Redis memakai hash-tag `{cluster}` agar operasi Lua berada pada slot Redis Cluster yang sama.
- Heartbeat dari generasi proses baru menggantikan generasi lama untuk ID node yang sama.
- Rekonsiliasi atomik membuang lease kedaluwarsa dan koneksi yatim yang tidak lagi memiliki node/instans aktif.

## Alur integrasi

1. Saat proses server mulai, buat ID instans unik yang baru dan panggil `perbaruiNode` secara berkala dengan TTL yang lebih panjang daripada interval heartbeat.
2. Setelah handshake WebSocket berhasil, daftarkan koneksi melalui `daftarkanKoneksi` dengan ID sesi, ID koneksi, dan masa berlaku lease.
3. Saat koneksi ditutup normal, panggil `hapusKoneksi`.
4. Jalankan `rekonsiliasi` berkala untuk memperoleh daftar node/koneksi aktif dan membersihkan entri kedaluwarsa/yatim.
5. Tetap gunakan pemeriksaan sesi otoritatif serta saluran pencabutan sesi fase 443–446. Rekonsiliasi kehadiran bukan pengganti otorisasi.

## Batasan keamanan dan operasional

- Metadata kehadiran bukan bukti autentikasi. Endpoint dan handshake tetap wajib memvalidasi sesi ke sumber autentikasi utama.
- Jangan menggunakan ulang ID instans setelah proses restart.
- Koneksi TCP/WebSocket yang hilang tidak dapat dipindahkan atau dipulihkan oleh registry. Klien membuat koneksi baru memakai tiket sekali pakai baru dari alur fase 447.
- Kegagalan Redis harus diperlakukan sebagai kegagalan operasi registry; jangan menganggap data kehadiran berhasil tersimpan.
- Pemanggil bertanggung jawab menjadwalkan heartbeat, registrasi koneksi, dan rekonsiliasi. Fase ini menyediakan penyimpan dan kontraknya, bukan menjalankan daemon server secara otomatis.

## Pengujian

`npm run test:realtime-cluster-presence-v448`

Pengujian mencakup heartbeat, kedaluwarsa node, beberapa koneksi per sesi lintas node, pergantian generasi saat restart, penghapusan koneksi, validasi input, dan adapter Redis dengan evaluasi Lua tiruan. Uji Redis sungguhan tetap dijalankan terpisah di CI saat layanan Redis tersedia.
