# Phase 594 — Integrasi kontrol kecerahan layar Linux

## Implementasi
- Menambahkan kunci pengaturan native `kecerahan` dengan nilai integer 0–100.
- Backend Linux membaca tingkat kecerahan melalui `brightnessctl get` dan `brightnessctl max`, lalu menormalisasi ke persentase.
- Mutasi menggunakan argumen tetap `brightnessctl set N%` tanpa shell atau input perintah bebas.
- Setelah mutasi, layanan membaca ulang nilai perangkat; keberhasilan tidak diklaim tanpa readback.
- Kapabilitas hanya diumumkan bila perangkat dan utilitas dapat dibaca.
- Host WebKit C, kontrak layanan, validasi nilai, dan pemetaan audit diperbarui.
- Pusat Pengaturan menampilkan panel slider kecerahan pada kategori Tampilan & Personalisasi.

## Keamanan dan kompatibilitas
- Tidak menggunakan sudo dan tidak menaikkan hak akses secara otomatis.
- Jika brightnessctl tidak tersedia, tidak ada perangkat backlight yang terdeteksi, atau izin OS menolak perubahan, kontrol tetap tidak tersedia/gagal dengan jelas.
- Perangkat monitor eksternal tertentu tidak mendukung pengaturan brightness melalui backlight sysfs; dukungan DDC/CI belum diklaim.

## Pengujian
- Tes backend Linux mencakup baca, terapkan, readback, dan penolakan nilai di luar 0–100.
- Build host native dan seluruh CI masih harus lulus sebelum merge.
- Pengujian pada panel fisik tetap diperlukan.
