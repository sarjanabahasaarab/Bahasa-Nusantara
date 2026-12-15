# Fase 403 — identitas platform pada Manajemen Aplikasi

## Perubahan
- Setiap aplikasi pada daftar inventaris menampilkan platform asal: Linux, Windows, macOS, Android, NUSANTARA OS, atau Tidak diketahui.
- Format paket dan status kesiapan runtime ditampilkan terpisah dari sumber distribusi.
- Informasi runtime tidak menjanjikan kompatibilitas. Windows/macOS/Android tetap berstatus runtime belum tersedia pada host Linux jika belum ada runtime terverifikasi.
- Inventaris dan operasi install/uninstall tetap tunduk pada API host dan gerbang keamanan; metadata katalog tidak memberikan hak perubahan sistem.

## Pengujian
Jalankan `npm run test:desktop-app-platform-ui-v403`.
