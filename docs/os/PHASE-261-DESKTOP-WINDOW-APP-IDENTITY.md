# Phase 261 — Identitas Aplikasi pada Jendela Desktop

## Tujuan
Menghilangkan pencocokan aplikasi berdasarkan lebar jendela dan menyediakan label aplikasi yang stabil pada Taskbar.

## Perubahan
- Tambahkan `app_id` ke struktur jendela Window Manager.
- Definisikan identitas bawaan: Berkas, Peramban, Editor, Terminal, dan Pengaturan.
- Start Menu menyimpan identitas aplikasi saat membuat jendela dan mencari jendela yang sudah ada berdasarkan `app_id`, bukan ukuran jendela.
- Taskbar merender label pendek sesuai identitas: BERKAS, WEB, EDITOR, TERM, dan SETELAN.
- Jendela umum tanpa identitas menggunakan label JENDELA.
- Label Taskbar hanya digambar jika tombol cukup lebar; tidak ada teks yang meluber ke tombol tetangga.
- Perbarui pengujian regresi Phase 256–258 agar mengompilasi renderer teks dan memeriksa geometri/label baru.

## Pengujian
Workflow Phase 261 menggunakan C11 dengan `-Wall -Wextra -Werror -pedantic`. Pengujian memverifikasi jendela generik selebar 720 piksel tidak dianggap sebagai aplikasi Berkas, identitas aplikasi tetap stabil, label Taskbar digambar, dan aktivasi jendela diminimalkan berfungsi.

## Batasan
- Judul jendela bebas yang dapat diubah pengguna belum tersedia; label Taskbar memakai nama aplikasi bawaan.
- Belum divalidasi pada framebuffer ARM64 fisik.
