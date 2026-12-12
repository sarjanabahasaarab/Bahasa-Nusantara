# Phase 282 — Dialog Operasi Pengelola Berkas

## Perubahan
- Dialog teruji untuk Salin, Pindah, dan Ganti Nama pada satu berkas terpilih.
- Salin/Pindah hanya menerima folder tujuan yang benar-benar terdaftar sebagai direktori.
- Ganti Nama memvalidasi nama daun; pemisah direktori, titik relatif, karakter kontrol, dan nama kosong ditolak.
- Konfirmasi menjalankan operasi melalui controller Phase 278 lalu menyegarkan daftar.
- Batal menutup dialog tanpa mengubah metadata.
- Workflow mengompilasi C11 ketat dengan AddressSanitizer dan UndefinedBehaviorSanitizer.

## Batasan
- Ini adalah model dialog/controller; rendering dialog ke desktop dan input field visual masih tahap berikutnya.
- Operasi hanya satu berkas per dialog; operasi multi-berkas belum didukung.
- Store hanya metadata RAM. Salin belum menyalin byte isi berkas dan tidak ada disk/FAT/Android storage I/O.
