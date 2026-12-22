# Fase 512 — Kontrak Layanan Sistem Native

## Tujuan
Menetapkan batas API sistem yang netral terhadap host. UI NUSANTARA memakai kontrak ini; implementasi native berada di bawahnya. Tidak ada ketergantungan wajib pada Linux, Windows, macOS, Android, DBus, NetworkManager, systemd, atau shell host.

## Cakupan kontrak
- Jaringan: inventaris perangkat, baca konfigurasi, ubah radio/konfigurasi.
- Perangkat: inventaris hardware dan status driver.
- Keamanan: status perlindungan dan permintaan audit.
- Paket: inventaris paket terpasang.
- Daya: sumber daya dan profil daya.

Setiap subsistem opsional dan mengumumkan kapabilitas yang benar-benar tersedia. Fitur yang tidak tersedia harus dinyatakan tidak didukung.

## Keamanan
Host memvalidasi sesi, otorisasi, kebijakan, dan input; mutasi dicatat dalam audit dan wajib diikuti readback keadaan aktual. Renderer tidak mengirim token administrator, sandi, atau material kunci. Validasi envelope di sisi renderer hanyalah pertahanan tambahan.

## Batas fase
Tipe dan pengujian kontrak ini belum menyediakan daemon, transport IPC, kernel service, driver, otorisasi nyata, atau backend perangkat keras. Adapter Linux yang sudah ada tetap adapter pengembangan terpisah, bukan implementasi native final.

## Kriteria
Kontrak bebas API Linux, layanan opsional, respons sukses/gagal tervalidasi, dan tidak menempatkan rahasia pada renderer.
