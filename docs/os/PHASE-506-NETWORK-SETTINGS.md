# Fase 506 — Pengaturan Jaringan dan Internet

## Isi
- Menambahkan halaman konektivitas Wi-Fi, Bluetooth, Ethernet, dan internet di Pusat Pengaturan.
- Menampilkan alamat IP, gateway, DNS, nama Wi-Fi, dan jumlah perangkat Bluetooth bila disediakan host native.
- Menambahkan kontrol Wi-Fi/Bluetooth yang hanya aktif jika host native menyediakan API perubahan dan status perangkat tersedia.
- Setelah perintah, UI membaca ulang status; UI tidak menganggap perubahan berhasil tanpa konfirmasi boolean dari host.
- Menormalisasi respons dan membatasi tipe, panjang teks, jumlah DNS, dan rentang jumlah perangkat.

## Kontrak native
Host dapat menyediakan `nusantaraNative.jaringan.bacaStatus()` dan `nusantaraNative.jaringan.atur('wifi' | 'bluetooth', aktif)`. `atur` harus mengembalikan `true` hanya setelah host menerima dan menerapkan perintah. Ini kontrak; backend OS tetap harus mengimplementasikannya.

## Batasan
Pemindaian SSID, pemilihan jaringan, autentikasi, IP/DNS manual, VPN, proxy, hotspot, dan diagnostik rute belum disambungkan. Tidak ditampilkan data palsu saat host tidak tersedia.

## Pengujian
`pengujian/desktop/uji_status_jaringan_fase506.ts` menguji normalisasi status valid, tipe tidak cocok, nilai di luar batas, dan input bukan objek.
