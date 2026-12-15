# Phase 319 — Penutupan Menu Mulai dan Perutean Papan Ketik

## Tujuan
Membuat Menu Mulai NUSANTARA berperilaku seperti lapisan desktop yang benar: klik di luar panel menutup menu, tombol Escape menutup menu, dan interaksi di dalam panel tidak diteruskan ke jendela aplikasi di belakangnya.

## Perubahan
- Callback pointer-up pada router kini dapat menandai peristiwa telah dikonsumsi.
- Callback key-down ditambahkan agar lapisan UI dapat menangani tombol sebelum peristiwa mencapai pengendali papan ketik jendela.
- Klik logo NUSANTARA membuka/menutup Menu Mulai dan dikonsumsi oleh lapisan menu.
- Klik ubin aplikasi atau ruang kosong di dalam panel dikonsumsi.
- Klik di luar panel menutup menu lalu tetap diteruskan ke pengendali pointer desktop.
- Escape menutup menu dan dikonsumsi saat Menu Mulai terbuka.

## Pengujian
Workflow GitHub Actions mengompilasi pengujian integrasi dengan Clang, peringatan diperlakukan sebagai kesalahan, serta AddressSanitizer dan UndefinedBehaviorSanitizer. Pengujian mencakup toggle logo, area kosong panel, Escape, klik luar, dan jalur peluncuran Berkas yang belum memiliki mount tervalidasi.

## Batasan
Fase ini mengatur perutean input dan penutupan panel. Ia tidak menyatakan bahwa semua aplikasi sudah terpasang atau bahwa sistem berkas telah berhasil di-mount pada perangkat fisik.
