# Phase 590 — Nusantara Desktop visual system dan aplikasi bawaan fungsional

## Arah desain
Menggabungkan desktop windowing dan taskbar Windows dengan menu bar, dock terpusat, sudut membulat, dan material kaca/translucent ala macOS. Identitas NUSANTARA memakai biru malam, aksen emas hangat, ikon berwarna, dan tipografi sistem agar tetap ringan serta mudah dibaca. Layout menyesuaikan layar kecil.

## Aplikasi yang kini mempunyai interaksi nyata
- Kalkulator: operasi +, -, ×, ÷, %, kurung, angka desimal, hapus, dan evaluasi dengan parser aritmetika terbatas tanpa eval atau Function.
- Kalender: navigasi bulan, pemilihan tanggal, catatan agenda, dan penyimpanan lokal.
- Pengolah Kata/Catatan: edit judul dan isi, hitung kata, simpan ke penyimpanan lokal.
- Pemutar Musik, Pemutar Video, dan Galeri: pilih file lokal dan gunakan kontrol audio/video/image browser.
- Peramban: input alamat/pencarian membuka URL melalui browser eksternal default dengan target blank dan relasi aman.
- Terminal: hanya perintah bantuan/versi/bersihkan lokal; perintah native lain ditolak secara eksplisit sampai shell host aman tersedia.
- Berkas dan Pengaturan tetap menggunakan komponen/layanan yang sudah tersedia.

## Interaksi shell
Quick settings Wi-Fi/Bluetooth dapat ditoggle pada preview, suara dan status perangkat membuka Pusat Pengaturan, tombol daya membuka panel cepat, launcher/dock mengelola jendela, dan kontrol jendela minimize/maximize/close berfungsi pada shell.

## Batasan yang dinyatakan
Ini merupakan shell desktop React/preview. Penyimpanan catatan dan agenda menggunakan localStorage browser pada preview, belum filesystem native. Pembukaan web memakai browser eksternal, bukan engine browser tersemat. Pemutar media membaca file lokal yang dipilih pengguna. Terminal belum mengeksekusi perintah OS. Aplikasi Office penuh, studio desain, toko aplikasi, mail, compositor native, dan peluncuran proses native masih perlu implementasi serta pengujian host tersendiri.

## Pengujian
Tes shell diperluas dengan uji parser kalkulator (prioritas operator, tanda unary, kurung, modulo, desimal, pembagian nol, dan input invalid), serta pemeriksaan kontrak untuk persistensi kalender/dokumen dan lifecycle URL media.
