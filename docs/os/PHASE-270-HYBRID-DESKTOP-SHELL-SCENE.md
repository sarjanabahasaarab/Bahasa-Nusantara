# Phase 270 — Adegan Shell Desktop Hibrida

## Arah tampilan
- Bilah menu atas mengambil inspirasi macOS dan memakai label Indonesia.
- Dock bawah menyediakan area ikon aplikasi.
- Panel Mulai mengambil pola Windows dan dapat ditampilkan melalui parameter status.
- Nama menu dan aplikasi menggunakan bahasa Indonesia.

## Implementasi
Modul `desktop-shell-scene-v1` membangun perintah gambar berbasis persegi panjang dan teks bitmap. Adegan ini dapat digabungkan dengan perintah jendela desktop pada tahap integrasi berikutnya.

## Batasan yang dinyatakan
- Render saat ini memakai warna opak; efek blur dan transparansi sungguhan belum tersedia.
- Ikon Dock masih berupa blok warna sementara, bukan ikon aplikasi final.
- Panel Mulai dikendalikan pemanggil; modul ini belum menghubungkan tombol fisik/layar sentuh ke status panel.
- Modul ini belum menggantikan atau mengubah loop boot desktop.

## Validasi
Workflow Phase 270 mengompilasi dengan C11 dan peringatan ketat, lalu memeriksa bilah atas, Dock, variasi panel Mulai, dan argumen tidak valid.
