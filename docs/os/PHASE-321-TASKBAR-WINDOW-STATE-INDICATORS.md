# Fase 321 — Penanda Status Jendela pada Bilah Tugas

## Tujuan
Membuat status jendela terbaca langsung dari bilah tugas NUSANTARA OS.

## Perubahan
- Jendela aktif menampilkan garis biru di bagian bawah tombol.
- Jendela yang diminimalkan menampilkan titik amber di tengah bagian bawah tombol.
- Jendela biasa menampilkan garis dasar netral.
- Kapasitas buffer diperbarui untuk menyediakan satu perintah gambar penanda tambahan per jendela.
- Pengujian integrasi memeriksa posisi, ukuran, dan warna penanda untuk status aktif dan diminimalkan.

## Validasi
GitHub Actions mengompilasi dengan Clang, peringatan sebagai kesalahan, AddressSanitizer, dan UndefinedBehaviorSanitizer.

## Batasan
Penanda mengikuti status window manager pada saat fungsi gambar dipanggil. Penyegaran layar tetap bergantung pada siklus render/compositor desktop.
