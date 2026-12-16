# Fase 379 — Jembatan host inventaris aplikasi

## Perubahan
- Menyediakan `buatHostInventarisAplikasi()` sebagai implementasi konkret API host v1 `aplikasi.listar()`.
- Memanggil enumerator native Fase 378 dari sisi host, bukan renderer.
- Memvalidasi struktur, batas 2.000 aplikasi, ID unik, metadata, status, dan izin.
- Mengubah kegagalan menjadi respons aman tanpa membocorkan pesan proses internal.

## Integrasi executable
Executable desktop harus menggabungkan objek `aplikasi` yang dikembalikan factory ini ke objek `window.nusantaraNative` yang sudah diekspos melalui mekanisme preload/IPC tepercaya. Jangan menaruh implementasi Node.js atau akses child_process di renderer. Factory ini menjadi titik integrasi host, tetapi belum otomatis mengubah preload atau executable desktop yang tidak berada pada modul ini.

## Batasan
- Dukungan enumerasi Linux masih dpkg; Windows membaca uninstall registry; macOS memakai System Profiler.
- Pengujian menggunakan injeksi fungsi baca dan tidak mengklaim telah menjalankan enumerasi pada mesin Windows/macOS/Linux pengguna.
- Operasi pemasangan dan penghapusan NAS tidak termasuk fase ini.

## Pengujian
`npx tsx pengujian/desktop/uji_host_inventaris_aplikasi_fase379.ts`
