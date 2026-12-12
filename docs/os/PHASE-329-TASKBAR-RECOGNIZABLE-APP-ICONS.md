# Phase 329 — Ikon Aplikasi Bilah Tugas yang Mudah Dikenali

## Tujuan
Mengganti penanda kotak berwarna tunggal dengan ikon mini yang memiliki bentuk berbeda untuk aplikasi inti NUSANTARA OS.

## Perubahan
- Berkas memakai bentuk folder dengan tab dan garis isi.
- Peramban memakai bingkai jendela, bilah atas, dan penanda halaman.
- Editor memakai lembar dokumen dan garis teks.
- Terminal memakai panel dan simbol prompt sederhana.
- Setelan memakai bentuk kontrol bersilang.
- Ikon dibangun dari perintah gambar persegi panjang yang sudah didukung renderer; tidak menambah ketergantungan aset eksternal.

## Kapasitas dan pengujian
- Batas kapasitas renderer dinaikkan untuk menampung hingga tiga bagian ikon per jendela.
- Uji memeriksa geometri dan warna tiga bagian ikon Berkas.
- Uji buffer terlalu kecil disesuaikan dengan kebutuhan maksimum baru.
- Workflow memakai Clang C11, peringatan ketat, AddressSanitizer, dan UndefinedBehaviorSanitizer.

## Batasan
Ikon mini ini merupakan bentuk geometris sementara yang konsisten pada framebuffer; belum menggantikan paket aset ikon resolusi tinggi final.
