# Fase 381 — Penyatuan Kontrak Host Native v1

## Tujuan
Menyatukan bentuk API yang digunakan Pusat Pengaturan desktop agar inventaris aplikasi dan layanan Pengaturan membaca objek `window.nusantaraNative` dengan versi kontrak yang sama.

## Perubahan
- Menambahkan `src/desktop/settings/kontrak-host-native.ts` sebagai sumber tipe bersama.
- Mendefinisikan layanan `aplikasi.listar()` dan kontrak layanan `pengaturan` di bawah `versiApi: 1`.
- Menghapus deklarasi global `window.nusantaraNative` yang sebelumnya hanya berada di adapter Pengaturan.
- Menghubungkan pembaca inventaris aplikasi ke kontrak global bersama.
- Menambahkan pengujian bahwa inventaris dan Pengaturan dapat menggunakan satu objek host v1, serta menolak versi yang tidak cocok.

## Batasan
Fase ini menyatukan kontrak dan pemakaian di sisi UI. Ini tidak membuat preload, IPC, atau executable host baru, dan tidak membuktikan bahwa `window.nusantaraNative` sudah disuntikkan oleh aplikasi desktop yang dipaketkan. Jika host tidak menyediakan API, UI tetap menampilkan layanan tidak tersedia dan tidak melakukan perubahan sistem.

## Keamanan
- Hanya API versi 1 yang diterima.
- Bentuk data inventaris tetap divalidasi sebelum ditampilkan.
- Renderer tidak memperoleh akses langsung ke `child_process`.
- Operasi instalasi/penghapusan dan perubahan pengaturan tetap bergantung pada implementasi host tepercaya.