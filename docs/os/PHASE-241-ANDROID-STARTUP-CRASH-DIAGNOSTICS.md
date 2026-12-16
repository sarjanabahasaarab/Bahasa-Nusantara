# Phase 241 — Bukti Diagnostik Crash Android

## Temuan awal

Pada workflow Mobile Native Validation run [47534724048](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47534724048), APK dan AAB berhasil dibuat, APK berhasil dipasang, `am start` mengembalikan `Status: ok`. Namun proses `id.nusantara.aplikasi` berhenti sesaat setelah peluncuran. Android melaporkan `APP CRASH (EXCEPTION)` pada `dumpsys activity exit-info`, tetapi log yang dikumpulkan sebelumnya tidak menampilkan stack trace aplikasi yang cukup untuk menentukan akar masalah.

## Perubahan diagnostik

- Ambil PID proses terakhir dari `dumpsys activity exit-info`.
- Simpan logcat khusus PID aplikasi, jika PID tersedia.
- Simpan buffer crash Android terpisah (`logcat -b crash`).
- Simpan log runtime/sistem yang relevan untuk AndroidRuntime, WebView, libc, dan ActivityTaskManager.
- Unggah berkas log sebagai artefak workflow agar kegagalan dapat ditelusuri tanpa menebak penyebab.

## Batas klaim

Fase ini meningkatkan observabilitas dan belum memperbaiki crash aplikasi. Android emulator tetap berstatus gagal sampai penyebab ditemukan, perbaikan dibuat, dan peluncuran ulang berhasil. Lulus emulator juga bukan sertifikasi perangkat Android fisik.
