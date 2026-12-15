# Fase 334 — Adapter Jembatan Pengaturan Native

## Tujuan
Menyediakan adapter konkret yang menghubungkan kontrak Fase 332 ke host desktop NUSANTARA melalui API versi 1.

## Implementasi
- Host dapat menyediakan `window.nusantaraNative` dengan `versiApi: 1` dan objek `pengaturan`.
- Adapter memeriksa versi dan keberadaan fungsi sebelum digunakan.
- Kapabilitas yang diterima disaring berdasarkan daftar pengaturan yang dikenal dan tipe boolean.
- Respons baca/terapkan diperiksa sebelum diteruskan ke layanan desktop.
- Peristiwa perubahan hanya diteruskan jika kunci dan nilainya valid.
- Desktop otomatis mendeteksi host saat tersedia; browser biasa tetap berjalan tanpa adapter.

## Kontrak host
Host harus menyediakan fungsi asinkron `bacaKapabilitas()`, `baca(kunci)`, dan `terapkan(kunci, nilai)`. Bentuk respons mengikuti `StatusLayanan` pada `layanan-pengaturan.ts`. Langganan perubahan bersifat opsional.

## Batasan penting
Fase ini membangun adapter sisi desktop dan kontrak integrasi. Belum ada implementasi host native, daemon, driver, atau layanan kernel yang disertakan. Karena itu browser normal akan tetap melaporkan layanan native belum tersedia. Perangkat keras baru dapat dikendalikan setelah aplikasi host yang tepercaya mengimplementasikan API ini.

## Pengujian
`npm run test:desktop-settings-bridge-v334`
