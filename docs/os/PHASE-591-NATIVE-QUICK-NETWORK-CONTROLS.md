# Phase 591 — Kontrol jaringan cepat terhubung ke host native

## Perubahan
- Tombol Wi-Fi dan Bluetooth pada panel cepat tidak lagi membalik state React secara lokal.
- Saat berjalan di host Linux WebKitGTK, desktop membaca status aktual melalui `window.nusantaraNative.jaringan.bacaStatus()`.
- Perubahan radio menggunakan `jaringan.atur()`, yang memanggil host native. Host menampilkan dialog GTK modal dengan pilihan batal sebagai default sebelum menjalankan `nmcli` atau `bluetoothctl`.
- Setelah operasi, UI membaca ulang status radio dan hanya memperbarui label dari data host. Pembatalan, kegagalan, dan hasil yang tidak dapat diverifikasi ditampilkan sebagai status eksplisit.
- Saat berjalan pada browser biasa/preview tanpa host, tombol radio dinonaktifkan dan status menjelaskan keterbatasan. UI tidak lagi menyimpan status radio palsu ke localStorage sebagai preferensi.
- Operasi tunggal dijaga dengan state busy agar klik berulang tidak mengirim permintaan bersamaan.

## Pengujian
Tes kontrak desktop memastikan integrasi bridge, fallback tanpa host, verifikasi baca ulang, dan guard dialog konfirmasi host Linux tetap ada. Ini pemeriksaan source-contract; bukan pengujian radio pada perangkat fisik.

## Batasan
Kontrol Wi-Fi/Bluetooth native bergantung pada Linux host dan layanan `nmcli`/ `bluetoothctl`. Build browser tidak memiliki izin mengubah radio. Pengujian perangkat nyata masih diperlukan.
