# Fase 336 — Katalog Pusat Pengaturan Terpadu

## Keputusan arsitektur
Seluruh pengelolaan konfigurasi dan layanan sistem NUSANTARA OS memiliki satu pintu utama: aplikasi **Pengaturan**. Pengaturan menjadi pusat navigasi dan administrasi; aplikasi khusus seperti Pengelola Berkas atau Terminal tetap boleh ada sebagai alat kerja, tetapi konfigurasi dan kontrol sistemnya dapat ditemukan dari Pengaturan.

## Kategori pusat
1. Sistem
2. Tampilan & Personalisasi
3. Aplikasi & Program — aplikasi terpasang, pemasangan, uninstall, izin, aplikasi bawaan
4. Toolbox & Perangkat Lunak — alat sistem, SDK, runtime, repositori
5. Perangkat Keras & Driver — inventaris, driver, firmware
6. Jaringan & Internet — Wi-Fi, Bluetooth, Ethernet, IP, DNS, VPN, proxy, diagnostik
7. Keamanan & Privasi — keamanan host, antivirus, karantina, firewall, sandbox, enkripsi
8. Akun & Hak Akses
9. Penyimpanan & Berkas
10. Daya, Baterai & Termal
11. Kinerja & Layanan Sistem — proses, layanan latar belakang, log
12. Pembaruan & Pemulihan — OS, aplikasi, driver, rollback, reset
13. Waktu, Bahasa & Wilayah
14. Suara, Kamera & Multimedia
15. Bantuan & Administrasi

## Aturan implementasi
- Katalog menjadi sumber data tunggal untuk navigasi dan status modul.
- Setiap modul harus menampilkan status nyata: tersedia, belum didukung, perlu izin, atau mengalami kegagalan. Status ini akan dipetakan oleh UI ketika integrasi berikutnya selesai.
- Tidak boleh menampilkan tombol yang seolah-olah berhasil mengubah perangkat jika backend native belum ada.
- Operasi berisiko (uninstall, perubahan driver/firmware, firewall, DNS, enkripsi, antivirus) memerlukan hak akses, konfirmasi yang jelas, validasi, dan pencatatan audit.
- Antivirus tidak boleh diklaim aktif sebelum mesin pemindai dan perlindungan real-time benar-benar tersedia serta diuji.
- Modul khusus dapat membuka aplikasi pendamping, tetapi tetap harus dapat ditemukan dan dikelola dari pusat Pengaturan.

## Status
Fase ini menambahkan katalog dan pengujian cakupan. Ini belum berarti seluruh fitur sudah diimplementasikan atau terhubung ke perangkat keras. Integrasi antarmuka dan layanan dilakukan bertahap setelah fondasi katalog.
