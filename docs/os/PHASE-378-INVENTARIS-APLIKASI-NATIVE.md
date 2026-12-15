# Fase 378 — Inventaris aplikasi native lintas platform

## Cakupan
Menambahkan enumerator baca-saja untuk katalog aplikasi bawaan host:
- Windows: entri uninstall registry HKLM/HKCU melalui PowerShell non-interaktif.
- Linux: paket terpasang dpkg melalui `dpkg-query`.
- macOS: aplikasi melalui `system_profiler SPApplicationsDataType`.

## Perlindungan
- Proses dipanggil melalui `execFile` (tanpa shell).
- Argumen tetap, batas waktu 15 detik, keluaran maksimum 12 MiB.
- Kegagalan tidak mengungkap detail internal proses.
- Tidak menjalankan pemasangan, penghapusan, atau perubahan konfigurasi.
- Metadata yang tidak tersedia (misalnya ukuran dan izin) ditandai kosong/tidak diketahui, bukan ditebak.

## Batasan integrasi
Modul ini merupakan adapter host yang dapat dipasang oleh executable host. Belum otomatis dihubungkan ke `window.nusantaraNative.aplikasi.listar()`; bootstrap host produksi harus menginjeksi hasil enumerator ini. Linux saat ini membaca katalog dpkg, bukan RPM/Flatpak/Snap. Inventaris Windows berbasis registry tidak mencakup seluruh aplikasi portabel atau paket yang tidak mendaftarkan uninstall entry. Hasil macOS mengikuti cakupan System Profiler.

## Pengujian
Jalankan:
```sh
npx tsx pengujian/desktop/uji_inventaris_aplikasi_native_fase378.ts
```
Tes menggunakan runner tiruan untuk menguji parser dan batas proses; verifikasi langsung pada tiga OS tetap diperlukan.
