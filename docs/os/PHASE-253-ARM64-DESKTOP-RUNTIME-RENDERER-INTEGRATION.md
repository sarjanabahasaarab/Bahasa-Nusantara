# Phase 253 — Integrasi Runtime Input Desktop ARM64 ke Renderer

## Tujuan

Membuktikan satu alur desktop yang tersambung dari antrean input, runtime desktop, pengelola jendela, sampai pembentukan perintah gambar renderer. Phase ini melanjutkan fondasi event pump (Phase 248), window renderer (Phase 244), dan validasi framebuffer frame pertama (Phase 252).

## Cakupan yang diuji

- Klik bilah judul jendela melalui antrean input untuk memindahkan fokus.
- Memastikan renderer menghasilkan perintah gambar dengan warna bilah judul jendela aktif.
- Menyeret jendela melalui event pointer dan memeriksa geometri hasilnya pada output renderer.
- Pintasan Super+Panah Atas untuk memaksimalkan jendela.
- Pintasan Super+Panah Bawah untuk memulihkan geometri sebelumnya.
- Pintasan Alt+F4 untuk menutup jendela aktif dan memastikan jumlah perintah renderer berkurang.
- Penghitungan event yang diproses dan konsumsi permintaan gambar ulang.

## Validasi otomatis

Workflow `.github/workflows/arm64-desktop-runtime-renderer-phase253.yml` mengompilasi modul terkait dengan C11 ketat (`-Wall -Wextra -Werror -pedantic`) lalu menjalankan `pengujian/os/uji_arm64_desktop_runtime_renderer_fase253.c`.

Pengujian ini menghubungkan runtime ke pembentukan daftar perintah renderer di host CI. Ia belum mengklaim bahwa input USB/HID fisik, driver perangkat, scan-out GPU, atau seluruh jalur framebuffer pada perangkat ARM64 nyata telah tersertifikasi. Bukti QEMU framebuffer Phase 252 tetap menjadi validasi boot/render terpisah.

## Kriteria penerimaan

- Semua assertion integrasi lulus pada workflow Phase 253.
- Tidak ada klaim perangkat fisik atau akselerasi GPU tanpa pengujian khusus.
- Perubahan tetap berada di branch kerja dan menunggu pemeriksaan CI/review sebelum penggabungan ke `main`.
