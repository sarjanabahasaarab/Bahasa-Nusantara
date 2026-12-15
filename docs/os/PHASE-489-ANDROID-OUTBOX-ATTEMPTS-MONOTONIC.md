# Fase 489 — Metadata Percobaan Outbox Android Monoton

## Perubahan
- Retry dengan ID dan konten pesan yang sama tetap menjadi no-op terhadap payload.
- Jika retry membawa jumlah percobaan lebih tinggi, nilai metadata di SQLite dinaikkan dalam transaksi yang sama.
- Nilai percobaan yang lebih rendah tidak boleh menurunkan metadata yang sudah tersimpan.
- Perubahan metadata tidak mengubah acara, ruang, payload, atau waktu pembuatan pesan.

## Pengujian
Unit test JVM memeriksa nilai percobaan naik, turun, tetap, dan percobaan awal. Pengujian ini memvalidasi aturan penggabungan metadata; pengujian transaksi SQLite melalui emulator/perangkat tetap diperlukan.

## Batasan
Belum ada sumber autentikasi sesi pengguna pada host Android yang dapat dipakai untuk mengikat operasi outbox secara aman. Identitas yang dikirim oleh JavaScript tidak boleh dianggap sebagai bukti autentikasi.
