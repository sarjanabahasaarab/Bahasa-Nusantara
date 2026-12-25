# Phase 595 — Perbaikan penerapan kecerahan pada backend Linux

## Temuan
Audit pasca-integrasi Phase 594 menemukan bahwa pembacaan kecerahan dan deteksi kapabilitas sudah tersedia, tetapi jalur mutasi di backend TypeScript host belum memiliki cabang `brightnessctl set`. Akibatnya, UI dapat menampilkan kontrol sebagai tersedia namun penerapan dari jalur host TypeScript gagal dengan nilai tidak valid.

## Perbaikan
- Tambahkan operasi tetap `brightnessctl set N%` untuk nilai numerik 0–100.
- Tetap menggunakan pemanggilan proses tanpa shell dan tanpa sudo.
- Gunakan mekanisme readback yang sudah ada setelah perintah berhasil.
- Pertahankan fail-closed ketika utilitas/perangkat tidak tersedia.

## Validasi
Regresi backend pada Phase 594 telah mencakup pembacaan, perubahan, verifikasi nilai, dan penolakan nilai di luar rentang. CI pada PR ini wajib dijalankan sebelum perubahan digabungkan.
