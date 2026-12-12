# Fase 324 — Gulir Bilah Tugas dengan Tetikus dan Sentuhan

## Tujuan
Menghubungkan API gulir daftar jendela Fase 323 ke jalur masukan desktop.

## Perubahan
- Router masukan menyediakan callback peristiwa tambahan.
- Roda tetikus pada area bilah tugas menggeser daftar satu posisi.
- Gerakan sentuh pada area bilah tugas menggeser daftar setelah ambang 24 piksel.
- Aktivasi tombol memakai posisi daftar yang sedang digulir.

## Pengujian
Uji otomatis mengirimkan peristiwa roda tetikus, sentuhan mulai, gerak, dan akhir melalui antrean router masukan.
