# Fase 490 — Retry Outbox SQLite Desktop Monoton dan Atomik

## Perubahan
- Operasi simpan menggunakan transaksi SQLite `BEGIN IMMEDIATE` untuk menyatukan insert, pembacaan ulang ID, validasi konten, dan pembaruan metadata.
- Pengiriman ulang dengan pasangan identitas pengguna dan ID pesan yang sama hanya diterima jika acara, ruang, payload, dan waktu pembuatan tetap identik.
- Metadata `attempts` hanya dinaikkan ketika nilai retry lebih besar; retry terlambat tidak dapat menurunkannya.
- Konflik konten membatalkan transaksi dan tidak mengubah metadata tersimpan.

## Pengujian
Skrip `pengujian/desktop/uji_websocket_outbox_sqlite_fase484.sh` diperluas untuk memeriksa retry naik, retry terlambat, dan nilai metadata yang dibaca kembali dari SQLite. Workflow Fase 484 menjalankan skrip tersebut untuk perubahan ini.

## Batasan
- Pengujian CI Linux membuktikan perilaku SQLite native pada runner, bukan integrasi ke siklus autentikasi WebKit host.
- `user_id` masih merupakan ruang pemisah data yang diberikan pemanggil; belum ada sumber sesi autentikasi tepercaya di host Desktop.
- Tidak mengklaim exactly-once global atau sertifikasi perangkat fisik.
