# Phase 320 — Aktivasi Jendela dari Bilah Tugas

## Tujuan
Menghubungkan tombol aplikasi di bilah tugas dengan pengelola jendela ARM64 agar pengguna dapat kembali ke aplikasi yang sedang berjalan.

## Perilaku
- Tombol aplikasi pada bilah tugas mengidentifikasi jendela berdasarkan ruang kerja dan posisi tombol.
- Jendela yang diminimalkan dipulihkan.
- Jendela yang sudah tampil difokuskan.
- Klik tombol aplikasi saat Menu Mulai terbuka juga menutup Menu Mulai.
- Peristiwa yang berhasil ditangani dikonsumsi sebelum mencapai pengendali pointer jendela.

## Validasi
Pengujian integrasi membuat jendela uji, meminimalkannya, lalu mengirim pointer-up melalui antrean input desktop. Pengujian memeriksa status jendela, active_id, ID jendela terakhir, dan penghitung aktivasi bilah tugas.

Fase ini tidak mengklaim bahwa seluruh aplikasi sudah terimplementasi; ia menghubungkan kontrol bilah tugas ke jendela yang memang sudah terdaftar.
