# Fase 323 — Pengguliran Daftar Jendela Bilah Tugas

## Tujuan
Memungkinkan pengguna menjangkau jendela yang tidak muat di ruang horizontal bilah tugas.

## Perubahan
- Menambahkan keadaan gulir dengan indeks jendela pertama yang terlihat.
- Menghitung jumlah tombol yang terlihat berdasarkan lebar layar dan lebar minimum tombol.
- Menambahkan operasi gulir maju/mundur dengan pembatasan otomatis pada awal dan akhir daftar.
- Menambahkan pembangun tampilan bergulir dan aktivasi jendela pada koordinat tombol yang terlihat.
- Aktivasi tetap mengubah status jendela asli, bukan salinan tampilan sementara.

## Pengujian
- Membuat daftar 16 jendela pada layar 1024 piksel.
- Memastikan daftar dapat digeser melewati jendela pertama.
- Memastikan tombol yang terlihat mengaktifkan ID jendela yang benar.
- Memastikan gulir maju dan mundur dibatasi pada ujung daftar.

## Integrasi
API gulir ini menjadi fondasi untuk menghubungkan roda tetikus/gerakan sentuh pada tahap berikutnya. Integrasi input fisik dan indikator panah gulir belum diklaim selesai.
