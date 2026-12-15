# Fase 433 — Integrasi peristiwa keamanan layanan Pengaturan

## Tujuan
Menghubungkan operasi perubahan Pengaturan yang benar-benar diproses oleh host ke jurnal keamanan lintas-domain. Integrasi ini menggunakan domain `layanan_sistem`, bukan `jaringan_dns`: backend yang tersedia saat ini mengelola Wi-Fi, Bluetooth, dan volume, bukan konfigurasi DNS.

## Perubahan
- `HostLayananPengaturan` menerima penyimpan peristiwa keamanan opsional dari host tepercaya.
- Perubahan yang berhasil dan gagal dicatat setelah backend mengembalikan hasilnya.
- Penolakan izin dicatat sebagai `ditolak`.
- Ringkasan hanya menyebut nama pengaturan dan hasil. Nilai pengaturan, nama pengguna, token, dan rahasia lain tidak disalin ke jurnal.
- Bila operasi sistem sudah diproses tetapi penulisan jurnal gagal, hasil menyertakan `peringatanAudit`. Status operasi tidak dipalsukan menjadi gagal karena tindakan perangkat mungkin sudah terjadi dan tidak dapat dibatalkan secara aman.
- `StatusLayanan` menambahkan bidang opsional `peringatanAudit` untuk menyampaikan keadaan tersebut.

## Pengujian
`npm run test:settings-security-events-v433` menguji pencatatan hasil berhasil, ditolak, dan gagal; membaca ulang jurnal; verifikasi rantai integritas; serta peringatan saat jurnal tidak tersedia.

## Batasan
- Pengujian menggunakan backend tiruan untuk memverifikasi alur pencatatan; bukan bukti perubahan Wi-Fi/Bluetooth/volume pada perangkat nyata.
- Belum ada integrasi DNS, firewall, driver, atau layanan sistem lain.
- Executable host harus menginjeksi penyimpan persisten tepercaya. Tanpa penyimpan, layanan mempertahankan perilaku kompatibilitas sebelumnya dan tidak mengklaim audit terpadu aktif.
