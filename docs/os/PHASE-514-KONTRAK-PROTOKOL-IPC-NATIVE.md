# Fase 514 — Kontrak Protokol IPC Layanan Sistem Native v1

## Hasil
- Menambahkan kontrak pesan IPC native yang netral terhadap transport dan platform.
- Versi protokol, ID korelasi, nama layanan/metode, argumen, dan properti pesan divalidasi melalui allowlist.
- Batas pesan 64 KiB, empat argumen, kedalaman data, jumlah elemen, dan panjang teks diterapkan.
- Operasi mutasi memerlukan alasan yang jelas; operasi baca menolak alasan yang tidak relevan.
- Payload yang bukan JSON aman, angka non-finite, properti tak dikenal, dan metode arbitrer ditolak.

## Batas keamanan penting
- Kontrak ini hanya memvalidasi bentuk pesan. Ini bukan otorisasi dan bukan bukti bahwa pengguna adalah administrator.
- Renderer tidak boleh mengirim atau menentukan identitas sesi tepercaya. Host harus memperoleh sesi dari kanal autentikasi internal dan membangun `KonteksPermintaanNative` sendiri.
- Host tetap wajib memeriksa izin/kapabilitas, kebijakan, audit, validasi data domain, readback, dan pembatasan laju.
- Belum ada daemon kernel/userland, transport IPC native NUSANTARA, atau backend perangkat yang diimplementasikan pada fase ini.
- Router WebSocket/WebView lama tetap merupakan jalur host pengembangan yang spesifik runtime; ia tidak menjadi ketergantungan OS inti.

## Pengujian
Jalankan `npm run test:native-system-ipc-protocol-v1`.
