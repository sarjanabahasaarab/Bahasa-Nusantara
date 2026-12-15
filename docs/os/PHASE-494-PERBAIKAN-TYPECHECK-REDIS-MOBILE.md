# Fase 494 — Perbaikan TypeScript lint dan dependensi Redis

## Tujuan
Menangani galat pemeriksaan statis yang tercatat pada GitHub Actions setelah Fase 493 digabung.

## Perubahan
- Menambahkan pesan penegasan yang diwajibkan helper `pastikan` pada uji autentikasi WebSocket mobile.
- Menyesuaikan pemanggilan worker failover dengan kontrak `berhenti()` pada worker palsu.
- Menggunakan `@redis/client` secara langsung untuk tiga pengujian integrasi Redis yang hanya membutuhkan klien inti.
- Menambahkan `@redis/client@5.10.0` ke `dependencies` dan mengunci paket beserta `cluster-key-slot` pada `package-lock.json`.
- Memberi tipe eksplisit pada parameter strategi sambung ulang Redis dan jeda worker.
- Memperbaiki akses badan respons uji keamanan perangkat dari `body` menjadi `badan`, sesuai kontrak respons aplikasi.
- Memindahkan pemeriksaan status percobaan WebSocket ke helper agar TypeScript tidak mempertahankan penyempitan status yang sudah kedaluwarsa setelah perubahan status.

## Validasi
GitHub Actions pada PR ini menjalankan ulang `npm ci`, `npm run lint`, serta pekerjaan pengujian yang terkait. Status lulus hanya akan dinyatakan setelah hasil CI tersedia. Pengujian Redis nyata tetap memerlukan executable `redis-server` pada runner.

## Batasan
Perubahan ini memperbaiki tipe dan dependensi pengujian. Ini bukan bukti bahwa host Android/Desktop sudah memiliki sumber identitas sesi tepercaya atau bahwa sertifikasi perangkat fisik telah selesai.
