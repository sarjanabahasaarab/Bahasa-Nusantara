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
