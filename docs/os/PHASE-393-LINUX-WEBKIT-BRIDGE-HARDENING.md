# Fase 393 — Penguatan keamanan bridge host native Linux

## Perubahan

Host WebKitGTK Linux diperkuat pada batas IPC antara JavaScript UI dan proses native:

- Parser JSON memastikan muatan teratas benar-benar objek sebelum membaca anggota.
- ID, nama metode, dan kunci pengaturan harus bertipe string; argumen tidak lagi dibaca melalui accessor string tanpa pemeriksaan tipe.
- Callback penyelesaian internal dipasang sebagai properti non-writable dan non-configurable.
- Setiap permintaan memiliki batas waktu 10 detik. Permintaan yang kedaluwarsa dibersihkan dari peta pending.
- Jika pengiriman pesan WebKit melempar kesalahan, timer dan entri pending dibersihkan sebelum Promise ditolak.

## Batas keamanan

- Metode yang tersedia tetap hanya `bacaKapabilitas`, `baca`, dan `terapkan`.
- Kunci tetap dibatasi ke Wi-Fi, Bluetooth, dan volume.
- Eksekusi utilitas tetap menggunakan argumen tetap melalui `g_spawn_sync`, tanpa shell dan tanpa nama program dari renderer.
- Pengujian statis memeriksa kontrak; pengujian CI build/smoke tidak menggantikan uji perangkat Linux fisik.

## Validasi

CI harus membangun executable WebKitGTK dan menjalankan pengujian kontrak TypeScript. Pengujian manual pada mesin Linux diperlukan untuk memastikan layanan NetworkManager, BlueZ, dan PipeWire/WirePlumber berfungsi dengan izin sesi pengguna.
