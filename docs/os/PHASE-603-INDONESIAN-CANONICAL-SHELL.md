# Phase 603 — Mode perintah kanonis Bahasa Indonesia

## Tujuan
Menegakkan Bahasa Indonesia sebagai bahasa perintah bawaan NUSANTARA OS, bukan sekadar bahasa tampilan.

## Implementasi
- Tambahkan opsi parser `ShellParserOptions.izinkanAliasKompatibilitas`.
- Secara bawaan, parser hanya mendaftarkan nama perintah kanonis Bahasa Indonesia.
- Alias Inggris hanya aktif jika lapisan migrasi memintanya secara eksplisit.
- Perbarui pengujian untuk memastikan alias seperti `help`, `ls`, `mkdir`, `pwd`, dan `shutdown` ditolak dalam mode standar.
- Pengujian kompatibilitas tetap memastikan alias dapat digunakan ketika opsi eksplisit diaktifkan.
- Perbarui dokumentasi kebijakan bahasa shell.

## Batasan
Perubahan ini menegakkan bahasa pada parser shell runtime. Ini belum berarti seluruh UI, semua pesan sistem, compiler, API, dokumentasi pihak ketiga, atau kompatibilitas aplikasi telah diterjemahkan.

## Validasi
Jalankan tes parser shell, dispatcher VFS, TypeScript lint, dan seluruh pemeriksaan OS sebelum merge.
