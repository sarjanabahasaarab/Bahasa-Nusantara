# Fase 390 — Backend Pengaturan Linux

## Cakupan

Menambahkan backend host yang benar-benar menjalankan utilitas sistem Linux melalui pemanggilan proses tanpa shell:

- Wi-Fi: `nmcli radio wifi` untuk membaca dan mengaktifkan/menonaktifkan radio.
- Bluetooth: `bluetoothctl show` dan `bluetoothctl power`.
- Volume keluaran audio default: `wpctl get-volume` dan `wpctl set-volume`.

Kapabilitas hanya diumumkan apabila utilitas terkait tersedia, keluar dengan status sukses, dan nilai dapat dibaca serta dipahami. Setiap perubahan diverifikasi ulang dengan membaca nilai dari layanan sistem.

## Batas keamanan

- Tidak menggunakan `shell: true`, `sudo`, atau perintah gabungan.
- Host WebKitGTK meminta persetujuan melalui dialog GTK native sebelum mengaktifkan/menonaktifkan radio Wi-Fi atau Bluetooth. Dialog dimiliki proses host, bersifat modal, dan default ke Batal; renderer tidak dapat menyimulasikan klik persetujuan di dalam halaman.
- Nama executable dan argumen operasional ditentukan backend; renderer tidak dapat memasukkan perintah atau jalur.
- Batas waktu proses 3 detik dan keluaran dibatasi.
- Kunci lain seperti kunci layar, notifikasi, skala layar, dan nama pengguna tetap tidak didukung oleh backend ini. Tidak ada klaim bahwa pengaturan tersebut berubah.
- Backend ini belum otomatis aktif di executable desktop. Bootstrap native tepercaya tetap harus membuat backend, meneruskannya ke `buatHostPengaturan`, lalu menggabungkannya ke Host API v1. Sampai integrasi itu tersedia, UI harus tetap fail-closed.

## Verifikasi

`npm run test:linux-settings-backend-v390` menguji pembacaan, perubahan, verifikasi ulang, nilai tidak valid, utilitas hilang, keluaran tidak dikenal, dan penolakan platform selain Linux. Pengujian menggunakan runner tiruan; pengoperasian perangkat nyata tetap memerlukan uji desktop Linux dengan NetworkManager, BlueZ, dan PipeWire/WirePlumber.

## Status jaringan hanya-baca pada host WebKitGTK

Host Linux WebKitGTK menyediakan API `nusantaraNative.jaringan.bacaStatus()` untuk membaca:
- status radio Wi-Fi melalui `nmcli radio wifi`;
- status daya Bluetooth melalui `bluetoothctl show`;
- status koneksi perangkat Ethernet dan nama koneksi Wi-Fi aktif melalui `nmcli device status`.

Perintah `nmcli` menggunakan executable dan argumen tetap dari host. Renderer tidak dapat menyisipkan perintah, opsi, atau nama perangkat. Keluaran dibatasi 1 MiB dan dibangun menjadi JSON dengan JsonBuilder agar nama koneksi tidak disisipkan langsung ke string JSON.

Host hanya melaporkan bidang yang berhasil dibaca. Status koneksi perangkat tidak dianggap sebagai bukti akses internet; alamat IP, gateway, DNS, pemindaian SSID, VPN, dan hotspot belum diklaim tersedia dari API ini. Kontrol Wi-Fi/Bluetooth pada panel jaringan meneruskan permintaan ke jalur host yang sama dan tetap memerlukan dialog konfirmasi GTK native.
