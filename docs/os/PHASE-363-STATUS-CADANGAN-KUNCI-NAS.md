# Fase 363 — Status Cadangan Kunci Arsip Audit NAS

## Tujuan
Menampilkan metadata cadangan kunci terakhir pada Pengaturan tanpa menganggap cadangan tersedia hanya karena tombol simpan pernah ditekan.

## Perubahan
- Host menyediakan endpoint `statusCadanganKunciArsipAudit` yang hanya dapat dibaca setelah otorisasi administrator.
- Executable host dapat menginjeksi `statusCadanganKunciNative` untuk membaca metadata dari penyimpanan cadangan native.
- Metadata yang diterima dibatasi pada status tersedia, waktu ISO-8601, ID kunci, dan ukuran berkas. Jalur filesystem tidak pernah dikirim ke renderer.
- Host dan renderer memvalidasi ulang waktu, ID, dan ukuran (maksimum 16 KiB).
- Pengaturan menampilkan waktu cadangan terakhir, ID kunci, ukuran, atau pesan bahwa metadata belum tersedia.
- Setelah proses pencadangan, panel memuat ulang status dari host.
- Tidak ada waktu atau keberhasilan cadangan yang dibuat-buat oleh UI.

## Kontrak integrasi executable host
Executable host harus mengimplementasikan `statusCadanganKunciNative` dan membaca metadata yang benar-benar dicatat setelah dialog simpan native menyelesaikan penulisan. Jika belum tersedia, kembalikan `tersedia: false`. Metadata harus berasal dari host tepercaya dan tidak boleh menerima jalur dari renderer.

## Keamanan dan batasan
- Endpoint memakai otorisasi administrator yang sama dengan pengelolaan kunci NAS.
- Tidak ada kata sandi, material kunci, atau jalur berkas yang dikirim saat membaca status.
- Pengujian layanan memakai host tiruan; ini belum membuktikan binding metadata pada Linux, Windows, atau macOS nyata.
- Status tidak tersedia berarti executable host belum mengonfigurasi sumber metadata, bukan bukti bahwa tidak ada berkas cadangan di perangkat.
