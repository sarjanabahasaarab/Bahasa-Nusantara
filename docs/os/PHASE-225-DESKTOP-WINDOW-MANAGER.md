# Phase 225 — Pengelola Jendela Desktop NUSANTARA

Phase ini menambahkan pengelola jendela inti yang tidak bergantung pada backend tertentu.

## Kapabilitas
- Membuka dan mendaftarkan jendela.
- Fokus terpusat dan urutan-z.
- Minimalkan, maksimalkan, pulihkan, tutup dengan hook sebelum tutup.
- Memindahkan dan mengubah ukuran jendela dengan validasi nilai.
- Snapshot terurut untuk dikonsumsi renderer/compositor.
- Menyimpan geometri sebelum dimaksimalkan.

## Validasi
Workflow menjalankan instalasi dependensi, TypeScript lint, uji kontrak desktop-window-manager, dan build Vite.

## Batasan
Ini pengelola jendela di level framework TypeScript. Belum merupakan compositor native, scheduler proses, input driver, atau bukti tampilan desktop kernel di perangkat fisik. Integrasi ke compositor native adalah tahap berikutnya.
