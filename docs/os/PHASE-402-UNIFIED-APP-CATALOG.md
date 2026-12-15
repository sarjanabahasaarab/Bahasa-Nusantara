# Fase 402 — Katalog identitas aplikasi lintas platform

## Keputusan arsitektur
NUSANTARA OS menyediakan satu pengalaman Manajemen Aplikasi. Setiap aplikasi dicatat dengan asal platform, format paket, sumber distribusi, dan status kesiapan runtime. Pengelola format khusus menangani proses teknis di belakang satu antarmuka terpadu.

## Implementasi fase ini
- Menambahkan klasifikasi metadata Linux, Windows, macOS, Android, dan NUSANTARA OS.
- Mengenali format DEB, RPM, Flatpak, Snap, AppImage, EXE, MSI, DMG, PKG, APK, AAB, dan NAS jika metadata sumber menyatakannya.
- Asal yang tidak jelas ditandai "Tidak diketahui"; sistem tidak menebak dari nama aplikasi.
- Menandai Windows/macOS/Android sebagai runtime belum tersedia pada host desktop Linux saat ini.
- Klasifikasi tidak memberikan hak pemasangan, pembaruan, atau penghapusan. Inventaris tetap read-only.

## Batasan
Fase ini menyiapkan model identitas dan kontrak katalog, bukan mengklaim semua format dapat dipasang atau dijalankan. Setiap platform membutuhkan adapter installer dan runtime/compatibility yang benar-benar tersedia, diverifikasi, dan diberi izin oleh host native. AAB juga bukan paket instalasi langsung untuk perangkat Android; proses distribusinya memerlukan mekanisme Android yang sesuai.

## Pengujian
Jalankan `npm run test:unified-app-catalog-v402`.
