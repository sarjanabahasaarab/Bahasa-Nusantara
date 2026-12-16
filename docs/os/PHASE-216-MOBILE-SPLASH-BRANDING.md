# Phase 216 — Identitas Splash Screen Mobile

## Masalah
Template iOS sebelumnya selalu menghasilkan latar putih dan tidak menampilkan lambang. Parameter warna latar tidak digunakan. Android menerima string warna tanpa validasi.

## Perubahan
- Warna identitas NUSANTARA OS `#10182D` menjadi warna bawaan.
- Warna splash Android divalidasi sebagai `#RRGGBB`.
- Warna hex dikonversi ke kanal RGB sRGB pada storyboard iOS.
- Storyboard iOS menampilkan image view terpusat, `scaleAspectFit`, dan label aksesibilitas.
- Nama aset iOS bawaan `NusantaraOSMark` dapat disesuaikan dan divalidasi untuk mencegah injeksi XML.
- Kontrak drawable Android tetap `@drawable/ic_splash_logo`.

## Integrasi aset native
Proyek iOS yang memakai storyboard ini wajib menyediakan image set bernama `NusantaraOSMark.imageset` pada asset catalog dengan lambang resmi. Proyek Android wajib menyediakan drawable `ic_splash_logo`. Perubahan ini memperbaiki template generator; tidak mengklaim APK/IPA sudah dibangun atau diuji pada perangkat fisik.

## Pengujian
Workflow Phase 216 menjalankan kontrak warna bawaan/kustom, logo, tata letak, aksesibilitas, dan penolakan input XML tidak valid. Kontrak otomatis bukan pengganti build Xcode/Gradle atau uji perangkat.
