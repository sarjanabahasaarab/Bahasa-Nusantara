# Fase 325 — Kontrol Navigasi Bilah Tugas

## Tujuan
Membuat daftar jendela yang panjang dapat dinavigasi melalui tombol visual, sekaligus menunjukkan posisi relatif daftar.

## Perubahan
- Tambahkan tombol panah kiri dan kanan di ujung kanan bilah tugas ketika jumlah jendela melebihi kapasitas tampilan.
- Tambahkan penanda posisi gulir pada bagian bawah bilah tugas.
- Klik tombol panah menggeser daftar satu jendela dan diprioritaskan sebelum aktivasi jendela.
- Tambahkan hit-test kontrol agar area tombol tidak salah dianggap sebagai tombol aplikasi.

## Validasi
Workflow mengompilasi pengujian C11 dengan `-Wall -Wextra -Werror -pedantic`, AddressSanitizer, dan UndefinedBehaviorSanitizer.
