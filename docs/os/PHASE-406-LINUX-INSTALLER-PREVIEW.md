# Fase 406 — adapter pratinjau pemasangan Linux

## Hasil
- Menambahkan adapter Linux yang menghasilkan rencana simulasi DEB melalui apt-get dan RPM melalui dnf.
- Perintah memakai path executable tetap dan argumen terpisah; tidak menggunakan shell atau interpolasi command string.
- Rencana selalu bertanda `dapatDieksekusi: false`; modul ini tidak menjalankan perintah.
- Flatpak, Snap, dan AppImage ditolak sampai remote/kanal tepercaya atau pemeriksaan berkas lokal terikat secara aman pada manifest.

## Batas
Belum ada pemasangan, penghapusan, unduhan, elevasi hak akses, atau perubahan sistem. Fase berikutnya harus menyediakan pemilih berkas native, verifikasi tanda tangan/hash aktual, otorisasi administrator, audit persisten, staging dan rollback sebelum operasi nyata diaktifkan.

## Pengujian
`npm run test:linux-installer-preview-v406`.
