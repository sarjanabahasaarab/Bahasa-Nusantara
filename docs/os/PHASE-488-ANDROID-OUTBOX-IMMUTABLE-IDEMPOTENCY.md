# Fase 488 — Idempotensi Outbox Android yang Tidak Dapat Ditimpa

## Masalah
Penyimpanan Android sebelumnya menggunakan `SQLiteDatabase.CONFLICT_REPLACE`. Pengiriman ulang dengan pasangan akun dan ID pesan yang sama dapat mengganti isi pesan yang sudah tersimpan. Ini berbeda dari implementasi Desktop yang memeriksa konten tetap sebelum menerima retry.

## Perubahan
- Retry dengan `user_id` dan `message_id` yang sama serta konten tetap yang identik diterima sebagai operasi tanpa perubahan.
- Penggunaan ulang ID dengan acara, ruang, payload, atau waktu pembuatan berbeda ditolak.
- Penghitung percobaan tidak dianggap bagian dari konten tetap sehingga retry dapat memperbarui metadata percobaan tanpa mengubah pesan.
- Pemeriksaan dan penyimpanan berjalan dalam satu transaksi SQLite.

## Pengujian
Unit test JVM memeriksa retry identik, perubahan payload, perubahan acara/waktu, dan perubahan penghitung percobaan. Uji ini memvalidasi aturan pembanding; pengujian transaksi pada SQLite perangkat/emulator tetap diperlukan untuk sertifikasi runtime.

## Batasan
Fase ini tidak menghubungkan outbox ke autentikasi Android, tidak menambah jembatan JNI/WebView, dan tidak mengklaim pengujian perangkat nyata.
