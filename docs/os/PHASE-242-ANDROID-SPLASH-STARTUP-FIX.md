# Phase 242 — Perbaikan Crash Splash Screen Android

## Akar masalah terkonfirmasi

Workflow Mobile Native Validation run [47535527576](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47535527576), job Android, menghasilkan stack trace berikut:

- `Resources$NotFoundException` saat memuat `drawable/nusantara_splash_background.xml`.
- Penyebab terdalam: `XmlPullParserException: <bitmap> requires a valid 'src' attribute`.
- Crash terjadi saat `SplashScreen.installSplashScreen(this)` menginisialisasi jendela Activity, sebelum halaman utama ditampilkan.

## Perbaikan

Splash background kini berupa drawable `<shape>` dengan warna latar resmi NUSANTARA. Ikon resmi tetap disediakan terpisah melalui `windowSplashScreenAnimatedIcon` dan launcher icon. Dengan demikian background tidak lagi mencoba memuat JPEG melalui elemen `<bitmap>`.

## Validasi

Perbaikan harus dibuktikan oleh Android emulator: build APK, install, launch, dan verifikasi proses aplikasi tetap aktif. Unit test atau keberhasilan build saja tidak cukup untuk menyatakan startup lulus. Perangkat Android fisik tetap perlu diuji terpisah.
