# Fase 344 — Riwayat Aktivitas Audit di Pengaturan

## Perubahan
- Menambahkan endpoint baca-saja `nas.riwayatAudit({ terakhir })` pada host NAS API v1.
- Akses riwayat memerlukan pemeriksa izin administrator khusus; tanpa injeksi pemeriksa izin, akses ditolak.
- Endpoint hanya membaca jurnal yang sudah diverifikasi rantai integritasnya oleh pencatat audit Fase 343.
- Adapter renderer memvalidasi ulang struktur rekaman, tindakan, ID aplikasi, waktu, dan panjang pesan sebelum menampilkan.
- Menambahkan panel **Pengaturan → Keamanan & Privasi → Pusat Keamanan → Riwayat aktivitas paket NAS**, tombol muat ulang, hasil berhasil/gagal, alasan, ID aplikasi, dan waktu lokal.

## Batas cakupan
Panel ini hanya menampilkan aktivitas paket NAS yang direkam jurnal Fase 343. Ini bukan log seluruh sistem, antivirus, firewall, maupun seluruh aktivitas pengguna. Jika host belum menghubungkan jurnal persisten atau izin administrator, UI menampilkan status tidak tersedia dan tidak membuat data contoh.
