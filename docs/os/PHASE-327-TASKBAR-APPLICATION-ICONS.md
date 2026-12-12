# Phase 327 — Ikon Aplikasi pada Bilah Tugas

## Tujuan
Memberi identitas visual pada setiap aplikasi yang tampil di bilah tugas NUSANTARA OS, sehingga pengguna tidak hanya mengandalkan teks judul jendela.

## Perubahan
- Menambahkan penanda ikon ringkas berbasis identitas aplikasi: Berkas, Peramban, Editor, Terminal, dan Setelan.
- Jendela umum memakai warna netral.
- Ikon tetap ditampilkan pada item yang aktif maupun diminimalkan.
- Label aplikasi digeser agar tidak bertumpuk dengan ikon.
- Identitas aplikasi yang tidak dikenal tetap mendapat penanda bawaan.

## Pengujian
Workflow Phase 327 mengompilasi dan menjalankan pengujian ARM64 taskbar menggunakan Clang C11, peringatan ketat, AddressSanitizer, dan UndefinedBehaviorSanitizer.
Pengujian memastikan ikon aplikasi Berkas muncul pada posisi yang diharapkan, bersamaan dengan pengujian taskbar dan navigasi dari fase sebelumnya.

## Batasan
Ikon pada fase ini berupa penanda geometris berwarna, bukan aset gambar final. Pengujian CI belum menggantikan pengujian pada perangkat ARM64 fisik.
