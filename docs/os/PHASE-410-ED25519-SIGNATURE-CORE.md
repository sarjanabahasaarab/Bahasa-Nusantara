# Fase 410 — Inti verifikasi tanda tangan Ed25519

- Modul native menggunakan OpenSSL EVP untuk memverifikasi Ed25519.
- Format masukan: kunci publik mentah 32 byte, pesan manifest asli, tanda tangan detached 64 byte.
- Tidak ada normalisasi pesan; byte yang diverifikasi harus identik dengan byte yang ditandatangani.
- Pengujian membuat pasangan kunci sementara, menandatangani manifest, menerima tanda tangan sah, dan menolak manifest/tanda tangan/panjang masukan yang diubah.
- Build host Linux menautkan modul ini dan OpenSSL; CI menjalankan pengujian native.

## Batas fase
Modul kriptografi ini belum dihubungkan ke pemilih paket/manifest di bridge. Pengikatan manifest ke hash paket, pemilihan kunci dari trust store yang lolos audit, kebijakan penerbit dan pencabutan kunci masih menjadi pekerjaan berikutnya. Pemasangan/penghapusan tetap terkunci.
