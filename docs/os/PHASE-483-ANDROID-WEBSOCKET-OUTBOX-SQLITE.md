# Fase 483 — Outbox WebSocket Native Android dengan SQLite

## Tujuan
Menyediakan penyimpanan antrean pesan WebSocket yang berada di direktori privat aplikasi Android dan bertahan melewati proses aplikasi berhenti atau perangkat dimulai ulang.

## Implementasi
- Kelas `AndroidWebSocketOutboxStore` berbasis `SQLiteOpenHelper`, tanpa dependensi basis data eksternal.
- Kunci utama gabungan `user_id + message_id` menjaga ID pesan tetap unik per akun.
- Indeks akun/waktu untuk mengambil antrean akun aktif secara berurutan.
- Transaksi tulis dan operasi hapus yang mensyaratkan kecocokan akun serta ID pesan.
- Payload wajib JSON valid dan dibatasi 1 MiB; jumlah percobaan tidak boleh negatif.
- Write-ahead logging diaktifkan untuk ketahanan transaksi dan akses baca/tulis.

## Integrasi host
Host Android membuat satu `AndroidWebSocketOutboxStore` menggunakan application context. Konversikan record TypeScript outbox menjadi `Record` Java dan panggil `simpan` sebelum frame WebSocket dikirim. Pada ACK final `diterima` atau `duplikat`, panggil `hapus(userId, messageId)`. Jangan hapus untuk ACK nonfinal/ambigu. Saat logout, lepas transport dan jangan membaca antrean akun sebelumnya.

## Keamanan dan batasan
SQLite berada di sandbox privat aplikasi, tetapi file database tidak dienkripsi oleh kelas ini. Jangan menyimpan token, password, atau rahasia autentikasi di payload. Untuk kebutuhan perlindungan data-at-rest tingkat lanjut, gunakan enkripsi database dengan kunci yang dibungkus Android Keystore pada fase lanjutan. Kelas ini belum otomatis dipasang ke `MainActivity` atau bridge JavaScript; integrasi bridge dan siklus sesi harus dilakukan eksplisit oleh host.

## Pengujian
Workflow `mobile-native.yml` menjalankan unit test Gradle Android. Test fase ini memeriksa validasi record, identitas, percobaan, JSON, dan batas payload; uji siklus hidup SQLite pada emulator/perangkat fisik tetap diperlukan.
