# Fase 337 — Antarmuka Pusat Pengaturan Terpadu

## Hasil
Aplikasi Pengaturan desktop kini menggunakan komponen `PusatPengaturan` dan katalog resmi dari Fase 336.

## Fitur antarmuka
- Navigasi kategori di sisi kiri dengan jumlah modul per kategori.
- Pencarian lintas kategori berdasarkan nama modul, deskripsi, dan fitur.
- Daftar modul yang dapat dipilih untuk melihat rincian.
- Rincian modul memuat cakupan fitur dan status implementasi.
- Ringkasan jumlah kategori dan modul, termasuk modul bertahap dan roadmap.
- Status ketersediaan layanan native diteruskan dari pemeriksaan kapabilitas yang sudah ada.

## Aturan status
- **Bertahap** berarti sebagian antarmuka atau preferensi telah ada; bukan jaminan semua layanan native aktif.
- **Roadmap** berarti modul terdaftar tetapi belum tersedia secara operasional.
- Banner native mencerminkan hasil pemeriksaan layanan host; ketersediaan host tidak otomatis berarti setiap modul didukung.

## Batasan
Fase ini mengintegrasikan navigasi dan tampilan katalog ke desktop. Pemasangan/uninstall aplikasi, instalasi driver, DNS, firewall, antivirus, enkripsi, dan tindakan administrasi lain belum diaktifkan hanya dengan adanya menu. Masing-masing membutuhkan backend native khusus, hak akses, validasi, konfirmasi, audit, dan pengujian platform.

## Verifikasi
Workflow desktop menjalankan TypeScript lint, build Vite, pengujian shell desktop, kontrak layanan Pengaturan Fase 332–335, serta katalog Fase 336.
