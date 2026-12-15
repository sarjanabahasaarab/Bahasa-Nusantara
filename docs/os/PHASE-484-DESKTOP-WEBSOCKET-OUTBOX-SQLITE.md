# Fase 484 — Penyimpanan Outbox WebSocket Native Desktop dengan SQLite

## Implementasi
- Modul C mandiri untuk host Desktop Linux: `websocket_outbox_sqlite.h/.c`.
- SQLite memakai WAL, `synchronous=FULL`, timeout busy 5 detik, dan mode file basis data 0600.
- Primary key gabungan akun dan ID pesan, indeks akun/waktu, urutan deterministik.
- Simpan ulang ID yang sama bersifat idempoten jika isi immutable sama; benturan isi dikembalikan sebagai `NUSANTARA_OUTBOX_CONFLICT`, bukan menimpa pesan.
- API daftar, hapus berdasarkan pasangan akun/ID, dan hitung antrean per akun.
- Validasi teks, waktu, jumlah percobaan, dan payload maksimum 1 MiB.

## Integrasi host
Panggil `nusantara_outbox_save` sebelum mengirim frame WebSocket. Pada ACK final `diterima` atau `duplikat`, hapus dengan identitas pengguna sesi yang sama dan ID pesan. Jangan menghapus antrean pada ACK nonfinal atau ambigu. Pada startup/reconnect, baca antrean menggunakan `nusantara_outbox_list` hanya untuk akun yang sudah terautentikasi.

## Batasan
Modul ini disediakan untuk host Desktop Linux dan memakai SQLite sistem (`libsqlite3`). Belum dihubungkan otomatis ke WebSocket GTK/WebKit host, belum merupakan adaptor Windows/macOS, dan tidak mengenkripsi payload. Letakkan file database di direktori data privat pengguna dengan izin direktori yang ketat. Jangan simpan token atau rahasia autentikasi di payload. Validasi JSON payload tetap menjadi tanggung jawab lapisan protokol sebelum pemanggilan API.

## Pengujian
Jalankan `sh pengujian/desktop/uji_websocket_outbox_sqlite_fase484.sh`. Uji mengompilasi modul dengan peringatan sebagai galat dan memeriksa isolasi akun, urutan antrean, retry idempoten, konflik ID, hapus, validasi, serta mode file.
