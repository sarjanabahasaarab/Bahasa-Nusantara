# Fase 326 — Tata Letak Bilah Tugas Responsif

## Tujuan
Menjaga area aplikasi, tombol navigasi, dan indikator gulir tetap terpisah pada lebar layar berbeda.

## Perubahan
- Sisihkan ruang khusus untuk tombol navigasi saat daftar jendela melampaui kapasitas.
- Gunakan geometri layar yang sama untuk menggambar dan mengaktifkan item sehingga item terakhir tidak tertutup tombol.
- Pertahankan latar belakang bilah tugas hingga tepi kanan layar.
- Batasi gambar tombol navigasi pada lebar yang aman agar koordinat tidak mengalami underflow pada layar sangat sempit.
- Uji aktivasi item terakhir yang terlihat dan layar selebar 40 piksel.

## Validasi
Workflow mengompilasi pengujian C11 dengan peringatan ketat serta AddressSanitizer dan UndefinedBehaviorSanitizer.
