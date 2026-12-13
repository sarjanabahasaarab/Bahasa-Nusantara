# Fase 364 — Pencatatan Metadata Cadangan Native NAS

## Tujuan
Menghubungkan status cadangan dengan hasil penyimpanan berkas yang sebenarnya. Metadata hanya ditulis setelah dialog simpan native mengonfirmasi bahwa berkas cadangan berhasil disimpan.

## Alur
1. Host membuat bundle kunci terenkripsi.
2. Executable host menjalankan dialog simpan native dan menulis berkas.
3. Jika penyimpanan mengembalikan sukses, host membuat metadata terbatas: waktu ISO-8601, ID kunci, dan ukuran bundle.
4. Host memanggil `catatMetadataCadanganKunciNative` agar executable menyimpan metadata secara atomik di penyimpanan privat OS.
5. Endpoint status membaca kembali metadata melalui `statusCadanganKunciNative`.
6. Renderer hanya menerima status dan metadata yang sudah divalidasi; jalur berkas dan material kunci tidak pernah dikirim ke renderer.

## Kontrak executable host
- `catatMetadataCadanganKunciNative` harus menulis metadata secara atomik dan tahan crash (misalnya berkas metadata privat dengan penggantian atomik dan sinkronisasi disk, atau penyimpanan konfigurasi aman milik OS).
- Metadata harus diikat pada berkas cadangan yang benar-benar disimpan. Implementasi native sebaiknya menyimpan identitas berkas internal/hash bersama metadata dan memverifikasinya saat membaca status.
- `statusCadanganKunciNative` harus membaca metadata yang sama, memvalidasi bahwa cadangan masih tersedia, dan mengembalikan hanya waktu, ID kunci, serta ukuran.
- Jangan menerima jalur tujuan dari renderer. Jangan menyimpan kata sandi atau material kunci di metadata.

## Penanganan kegagalan
Jika berkas tersimpan tetapi metadata gagal dicatat, host melaporkan `berhasil: true` dan `metadataTercatat: false`. Ini membedakan keberhasilan penulisan berkas dari keberhasilan pencatatan status. UI tidak mengklaim metadata tersedia; administrator dapat mengonfigurasi penyimpanan metadata native lalu memeriksa ulang status.

## Pengujian dan batasan
Pengujian integrasi menggunakan binding native tiruan untuk memastikan urutan penyimpanan dan pencatatan metadata. Integrasi filesystem/keychain nyata pada Linux, Windows, dan macOS tetap harus disediakan executable host dan diuji pada perangkat masing-masing.
