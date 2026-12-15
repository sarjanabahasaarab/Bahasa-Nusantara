# Fase 357 — Siklus Hidup Kunci Arsip Audit NAS

## Tujuan
Menambahkan pengelolaan kunci AES-256 yang aman untuk arsip audit paket NAS.

## Implementasi
- Kunci baru dibuat dengan generator acak kriptografis Node.js pada proses host.
- Penyimpanan harus bersifat **create-only**: ID yang sudah ada tidak boleh ditimpa.
- Kunci diverifikasi dengan pembacaan ulang sebelum penunjuk aktif diubah.
- Pergantian penunjuk aktif dilakukan oleh adapter secara atomik.
- Kunci lama tetap dipertahankan agar arsip dengan `idKunci` lama masih dapat didekripsi.
- Material kunci sementara dibersihkan dari buffer setelah operasi.
- Tidak ada API penghapusan kunci pada pengelola ini; retensi/penghapusan hanya boleh menjadi fitur terpisah dengan pemeriksaan referensi arsip dan otorisasi administrator.

## Kontrak adapter native
Executable host harus menyediakan `simpanKunciBaru`, `tetapkanKunciAktif`, `ambilKunciAktif`, dan `ambilKunci`. Implementasi native wajib menyimpan rahasia pada keychain/secret store OS, menolak benturan ID, dan mengubah pointer aktif secara atomik. Renderer tidak boleh memanggil kontrak ini secara langsung.

## Pengujian dan batasan
Pengujian otomatis menggunakan penyimpanan tiruan untuk memeriksa pembuatan, verifikasi, aktivasi, rotasi, pembacaan kunci lama, validasi ID, dan penolakan duplikasi. Ini belum membuktikan provisioning native pada Linux Secret Service, Windows Credential Manager, atau macOS Keychain. Adapter native per platform perlu mengimplementasikan kontrak lifecycle sebelum fitur diaktifkan di perangkat nyata.
