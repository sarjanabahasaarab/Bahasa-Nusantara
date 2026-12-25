# Phase 224 — NUSANTARA Desktop Shell Preview

## Tujuan
Menyediakan pratinjau antarmuka desktop NUSANTARA dengan pola interaksi familier dari sistem operasi desktop modern, tanpa mengklaim bahwa shell web ini sudah menjadi desktop native kernel.

## Cara mencoba
Jalankan aplikasi web dan buka `/?mode=desktop`. Mode default tetap membuka IDE NUSANTARA yang sudah ada.

## Fitur pratinjau
- Desktop dengan wallpaper NUSANTARA dan pintasan aplikasi.
- Menu utama dengan pencarian aplikasi.
- Dock/taskbar, indikator waktu, dan panel pengaturan cepat.
- Jendela aplikasi yang dapat dipindah, diminimalkan, dimaksimalkan, dan ditutup.
- Pratinjau Berkas, Peramban, Editor NUSANTARA, Terminal, Pengaturan, Galeri, Kalkulator, dan Tentang.
- Pilihan wallpaper dan tata letak responsif untuk layar kecil.

## Batasan
Ini adalah shell UI berbasis React untuk validasi pengalaman dan alur interaksi. Aplikasi Berkas/Peramban dan sejumlah aplikasi lain masih menggunakan konten demonstrasi. Shell belum terhubung ke compositor native, input kernel, VFS, window server, driver GPU, atau layanan sistem; tidak membuktikan boot desktop native pada PC atau Android.


## Phase 588 — Katalog aplikasi terkelompok

Launcher kini menyediakan kategori Semua, Favorit, Perkantoran, Internet, Multimedia, Grafik & Desain, Pengembangan, Sistem, Pengaturan, dan Bantuan. Pencarian mencocokkan nama serta deskripsi aplikasi dan tetap bekerja bersama filter kategori. Katalog menambahkan pintasan Pengolah Kata, Lembar Kerja, Presentasi, Kalender, Surat, Pemutar Musik/Video, Studio Desain, Toko Aplikasi, dan Pusat Bantuan.

Aplikasi yang belum memiliki backend native tetap diberi tampilan placeholder yang menjelaskan status integrasinya; katalog tidak mengklaim aplikasi tersebut sudah menjalankan fungsi produksi. Tata letak launcher menyesuaikan layar kecil dengan navigasi kategori yang dapat digulir.
