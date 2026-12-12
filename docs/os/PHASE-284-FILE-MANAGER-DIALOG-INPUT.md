# Fase 284 — Interaksi Dialog Pengelola Berkas

## Perubahan
- Menambahkan dispatcher input untuk dialog Salin, Pindah, dan Ganti Nama.
- Klik pada kolom mengaktifkan fokus pengetikan.
- Mendukung karakter ASCII yang dapat dicetak dan tombol Backspace.
- Tombol Enter mengonfirmasi operasi; Escape dan tombol Batal menutup dialog tanpa mutasi.
- Klik tombol aksi utama menjalankan konfirmasi model dialog.
- Pengujian mencakup pengetikan tujuan, penyalinan metadata, penggantian nama, Enter, dan pembatalan.

## Batasan
- Dispatcher menerima event pointer/keyboard dari pemanggil; belum terhubung langsung ke driver touch, mouse, keyboard, atau event loop utama.
- Pengetikan saat ini ASCII, tanpa IME/Unicode.
- Pemilih folder visual belum tersedia; pengguna mengetik jalur folder yang sudah ada.
- Operasi tetap memodifikasi metadata RAM, bukan byte berkas di disk/FAT atau penyimpanan Android.
