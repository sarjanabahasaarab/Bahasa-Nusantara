# Fase 349 — Ekspor dan Pencadangan Arsip Audit NAS

## Implementasi
- Ekspor membuat salinan identik arsip terverifikasi; arsip sumber tidak dipindah, diubah, atau dihapus.
- Lokasi tujuan hanya diperoleh dari dialog simpan native yang diinjeksi executable host. Renderer hanya mengirim identitas arsip, bukan path.
- Host memerlukan otorisasi administrator, memverifikasi format, checksum, ukuran, jumlah entri, dan jurnal sebelum ekspor.
- File tujuan dibuat eksklusif (tidak menimpa file yang sudah ada), mode POSIX 0600, ditulis dan di-fsync, lalu dibaca ulang dan diverifikasi.
- Jalur tujuan harus cocok dengan nama arsip; direktori tujuan harus milik pengguna host dan seluruh komponen path menolak symbolic link.
- Pengaturan → Keamanan & Privasi → Riwayat Aktivitas Paket NAS menyediakan tombol “Ekspor salinan terverifikasi”.

## Kontrak executable host
- Konfigurasikan `pilihLokasiEksporAuditNative(namaSaran)` dengan dialog simpan asli OS.
- Kembalikan path absolut atau `null` jika pengguna membatalkan.
- Jangan menerima path dari renderer, command line web, atau input aplikasi.
- Ekspor native saat ini Linux/macOS. Windows memerlukan adapter ACL dan dialog penyimpanan Windows khusus.

## Batasan keamanan
- Ekspor adalah salinan arsip audit, bukan backup konfigurasi sistem, trust store, atau aplikasi.
- Mode 0600 dan pemeriksaan path melindungi file dari akses pengguna lain pada POSIX; tidak melindungi dari administrator/root yang menguasai proses host.
- Tidak ada sinkronisasi cloud, penjadwalan otomatis, atau enkripsi arsip ekspor pada fase ini.
