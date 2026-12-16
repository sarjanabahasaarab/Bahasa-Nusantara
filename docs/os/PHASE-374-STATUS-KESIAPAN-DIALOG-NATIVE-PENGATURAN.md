# Fase 374 — Status kesiapan dialog native di Pengaturan

## Perubahan
- Host menyediakan pemeriksaan baca-saja untuk executable dialog OS: PowerShell pada Windows, Zenity pada Linux, dan osascript pada macOS.
- Linux juga memeriksa apakah sesi grafis tersedia.
- Pengaturan Riwayat Aktivitas NAS menampilkan platform, metode, executable, dan alasan jika dialog belum siap.
- Jika pemeriksaan gagal, status hanya memberi informasi; jalur pemulihan tetap fail-closed.

## Batasan
Pemeriksaan ini tidak membuka dialog, tidak menguji tombol setuju/batal, dan bukan sertifikasi native UI. Uji interaksi nyata tetap perlu dilakukan pada Windows, Linux desktop, dan macOS.
