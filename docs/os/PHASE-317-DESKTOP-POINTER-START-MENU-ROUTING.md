# Fase 317 — Jalur Pointer Menu Mulai

## Implementasi
- Router input desktop kini menyediakan callback pointer-up yang dapat dipasang tanpa mengikat router ke aplikasi tertentu.
- Jembatan peluncur File Manager mendaftarkan callback tersebut.
- Saat menu Mulai terbuka, koordinat pointer-up diteruskan ke hit-test tile dan callback peluncur.
- Jika volume belum siap atau dependensi mount belum terpasang, permintaan BERKAS gagal dengan aman dan menu tetap terbuka.
- Memperbaiki salah ketik tipe data pada header peluncur Fase 316 yang ditemukan oleh CI.

## Integrasi
Pemilik desktop perlu memanggil `nusantara_arm64_fm_start_menu_launch_attach_input_v1` saat inisialisasi, mengubah status menu melalui `...set_open_v1`, dan memasukkan event pointer ke input router seperti biasa. Pointer-up kemudian diteruskan otomatis.

## Batasan
- Tombol ikon Nusantara di taskbar belum otomatis membuka panel; status buka menu masih dikendalikan pemanggil desktop.
- Perlu uji perangkat ARM64 fisik dan alur volume yang benar-benar mounted.
- Perubahan ini menyediakan event hook, bukan driver USB HID/touch.

## Validasi CI
Workflow fase ini juga mengompilasi router pointer/keyboard dan dependensi lifecycle serta mount adapter agar jalur klik diuji pada satu rangkaian.
