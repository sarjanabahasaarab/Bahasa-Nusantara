# Phase 602 — Konsistensi nilai kecerahan dan readback

## Temuan
Backend Linux menerapkan kecerahan dengan `brightnessctl set N%` dan mengembalikan hasil pembacaan sebagai persentase integer yang dibulatkan. Kontrak desktop dan host sebelumnya menerima angka pecahan. Nilai seperti 35.5 dapat diterapkan sebagai 36 lalu gagal pada pemeriksaan readback karena hasil tidak sama dengan input.

## Perbaikan
- Kunci `kecerahan` sekarang hanya menerima integer 0–100 pada layanan desktop, host, dan backend Linux.
- Volume tetap menerima angka pecahan dalam rentang 0–100.
- Tes layanan, host, dan backend menolak nilai kecerahan pecahan.
- UI slider tetap memakai langkah 1 sehingga perilaku pengguna konsisten dengan kontrak.

## Validasi
Jalankan ulang lint, desktop-shell, layanan pengaturan v332, host v335, dan backend Linux fase390.
