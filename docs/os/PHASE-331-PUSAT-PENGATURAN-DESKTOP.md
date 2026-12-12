# Fase 331 — Pusat Pengaturan Desktop

## Tujuan
Mengubah Pengaturan desktop dari empat label statis menjadi pusat pengaturan dengan navigasi halaman dan preferensi lokal.

## Implementasi
- Navigasi halaman Tampilan, Jaringan, Suara, Keamanan, dan Akun.
- Tampilan: pilihan wallpaper dan skala antarmuka.
- Jaringan: sakelar preferensi Wi-Fi dan Bluetooth.
- Suara: penggeser volume preferensi.
- Keamanan: preferensi kunci layar dan notifikasi.
- Akun: nama profil lokal pada antarmuka.
- Preferensi disimpan pada localStorage dengan kunci `nusantara-desktop-settings-v1`, dipulihkan saat desktop dibuka kembali.
- Uji kontrak memeriksa keberadaan navigasi, kontrol, penyimpanan, dan gaya.

## Batas integrasi saat ini
Sakelar Wi-Fi/Bluetooth, volume, kunci layar, notifikasi, skala tampilan, dan nama akun pada fase ini adalah preferensi antarmuka pratinjau. Fitur tersebut belum mengendalikan radio perangkat, layanan audio, autentikasi, compositor, atau akun kernel. Integrasi native memerlukan service API dan adaptor sistem operasi.

## Verifikasi
Jalankan:
```sh
npx tsx pengujian/desktop/uji_pusat_pengaturan_fase331.ts
```
