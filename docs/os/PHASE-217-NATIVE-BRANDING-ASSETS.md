# Phase 217 — Aset Identitas Native Android dan iOS

## Tujuan
Menghilangkan referensi logo splash yang tidak tersedia dan menghubungkan identitas resmi ke proyek native yang benar-benar ada di repositori.

## Android
- Theme aplikasi menggunakan AndroidX Core SplashScreen.
- Launcher Activity memanggil `SplashScreen.installSplashScreen(this)` sebelum `super.onCreate`.
- Ikon splash menggunakan resource yang tersedia: `@drawable/nusantara_os_icon_foreground`.
- Latar peluncuran sebelum Android 12 memakai warna navy dan bitmap lambang yang sama.
- Manifest mengaktifkan theme splash khusus NUSANTARA OS.

## iOS
- Proyek XcodeGen menunjuk `LaunchScreen.storyboard` melalui `UILaunchStoryboardName`.
- Asset catalog `NusantaraOSMark.imageset` menyertakan lambang SVG resmi NUSANTARA OS.
- Storyboard menampilkan lambang di tengah dengan latar `#10182D`.

## Pengujian dan batasan
Workflow Phase 217 memeriksa keterhubungan file, resource, manifest, tema, dan aset iOS. Ini adalah uji kontrak sumber. Build Android/iOS dan uji emulator/perangkat tetap harus dinyatakan berdasarkan workflow native masing-masing; CI Linux tidak dapat menjalankan build Xcode iOS.
