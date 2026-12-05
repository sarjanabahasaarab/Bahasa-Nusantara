# Phase 240 — Identitas Ikon NUSANTARA pada iOS

## Tujuan
Menyamakan identitas visual aplikasi iOS dengan aset ikon NUSANTARA yang sudah dipakai aplikasi Android, serta memastikan target App Store asset catalog tidak menunjuk ke AppIcon yang belum tersedia.

## Perubahan
- Pipeline macOS membuat `AppIcon.appiconset/AppIcon.png` berukuran 1024×1024 dari aset sumber resmi `nusantara_os_icon_foreground.jpg`.
- Pipeline memvalidasi file PNG dan `Contents.json` sebelum menjalankan Xcode.
- Konfigurasi XcodeGen menyatakan `ASSETCATALOG_COMPILER_APPICON_NAME: AppIcon` secara eksplisit.
- Aplikasi SwiftUI menampilkan `NusantaraOSMark` pada halaman utama.

## Validasi
- JSON asset catalog diperiksa dengan Python.
- Dimensi PNG diperiksa menggunakan `sips`.
- `xcodebuild test`, pemasangan, dan peluncuran simulator harus lulus di GitHub Actions sebelum fase dinyatakan selesai.

## Batas klaim
Keberhasilan simulator bukan sertifikasi perangkat iPhone/iPad fisik, bukan bukti signing distribusi, dan bukan bukti kesiapan App Store.
