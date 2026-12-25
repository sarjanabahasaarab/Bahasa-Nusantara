# Phase 589 — Integrasi Inventaris Aplikasi Native ke Launcher

## Ringkasan
Menu aplikasi Nusantara Desktop kini membaca inventaris aplikasi terpasang melalui `bacaInventarisAplikasiNative()` dan kontrak `window.nusantaraNative.aplikasi.listar()` yang sudah tersedia dari Host API v1. Integrasi memakai layanan baca-saja yang sudah ada, tidak menambahkan enumerator atau jalur IPC baru.

## Perilaku
- Kategori Terpasang menampilkan aplikasi yang dilaporkan host.
- Nama, versi, dan sumber metadata dapat dicari.
- Pengguna dapat memuat ulang inventaris.
- Status loading, kegagalan host, dan daftar kosong ditampilkan secara eksplisit.
- Metadata tetap divalidasi oleh layanan inventaris desktop sebelum ditampilkan.

## Keamanan dan batasan
PR ini tidak menjalankan executable dan tidak menerima program, argumen, atau path dari renderer. Kontrak host saat ini hanya mendukung `aplikasi.listar()`, bukan `aplikasi.luncurkan()`. Karena itu aplikasi pihak ketiga ditampilkan sebagai inventaris saja dan tidak diberi tombol peluncuran palsu. Kontrak launch membutuhkan desain otorisasi, allowlist identitas aplikasi, proses terisolasi, batas argumen, dan audit sebelum dapat diaktifkan.

## Verifikasi
Tes kontrak shell memeriksa penggunaan layanan inventaris, kategori Terpasang, status dan daftar native. Tes layanan dan host existing tetap menjadi sumber verifikasi validasi metadata dan kegagalan.
