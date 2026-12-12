# Phase 257 — Start Menu Desktop ARM64

## Tujuan
Menyediakan fondasi launcher aplikasi native yang terikat pada koordinat layar dan window manager ARM64 NUSANTARA OS.

## Implementasi
- Panel launcher 360 × 292 piksel (dibatasi ukuran layar), ditempatkan di atas area taskbar.
- Lima entri aplikasi sistem: Berkas, Peramban, Editor, Terminal, dan Pengaturan.
- Pembuatan perintah gambar panel dan tombol menggunakan kontrak compositor native yang sudah ada.
- Hit testing mengembalikan ID aplikasi stabil; klik di luar panel, celah antartombol, atau saat menu tertutup ditolak.
- Peluncuran membuat jendela melalui window manager; bila jendela aplikasi yang cocok sudah ada, fokus dipindahkan atau jendela diminimalkan dipulihkan.
- Tanpa alokasi dinamis; kapasitas perintah dibatasi.

## Pengujian
Workflow `ARM64 Desktop Start Menu — Phase 257` mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan uji panel, hit test, peluncuran, fokus, serta pemulihan.

## Batasan
- Font/label aplikasi belum digambar karena kontrak compositor native saat ini hanya mendukung piksel dan persegi panjang.
- Belum ada pengikatan input pointer global atau loop frame desktop; API build, hit test, dan launch siap diintegrasikan oleh shell.
- Belum diuji pada perangkat ARM64 fisik atau framebuffer perangkat nyata.
- Pencocokan jendela aplikasi saat ini memakai identitas ukuran jendela sementara; tahap berikutnya perlu metadata app-id eksplisit pada window manager.
