# Fase 285 — Jembatan Event Pengelola Berkas

## Perubahan
- Menambahkan satu dispatcher yang mengarahkan event pointer dan keyboard ke dialog yang sedang terbuka.
- Ketika dialog tertutup, pointer release diteruskan ke dispatcher interaksi File Manager.
- Pilihan Salin, Pindah, dan Ganti Nama dari menu konteks membuka model dialog dengan indeks berkas yang dipilih.
- Ketika dialog terbuka, karakter, Backspace, Enter, Escape, dan klik tombol diteruskan ke pengendali dialog.
- Hasil operasi dipetakan ke hasil event desktop yang konsisten.
- Menambahkan pengujian integrasi alur menu konteks → dialog → pengetikan → konfirmasi dan pembatalan.

## Cara integrasi
Event loop desktop perlu memanggil `nusantara_arm64_fm_event_bridge_dispatch_v1` untuk setiap event pointer-release/keyboard yang ditujukan ke jendela Pengelola Berkas. Inisialisasi bridge dilakukan setelah controller, interaction, dan dialog diinisialisasi.

## Batasan
- Ini adalah lapisan integrasi event pada sisi aplikasi; belum mendaftarkan dirinya ke event loop global atau driver mouse/touch/keyboard.
- Pemanggil tetap bertanggung jawab menerjemahkan koordinat layar ke koordinat jendela yang sesuai.
- Dialog masih memakai input ASCII dan folder tujuan berupa jalur yang diketik.
- Operasi masih memodifikasi metadata RAM, bukan byte berkas pada media penyimpanan.
