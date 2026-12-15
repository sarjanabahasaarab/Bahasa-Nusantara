# Phase 328 — Perbaikan Kapasitas dan CI Bilah Tugas

## Temuan
Audit Phase 327 menemukan dua ketidaksesuaian:
- Perintah workflow mengompilasi biner ke `/tmp/taskbar-application-icons`, tetapi menjalankan nama biner lama.
- Pemeriksaan kapasitas minimum renderer belum menghitung tambahan satu perintah gambar untuk ikon aplikasi.

## Perbaikan
- Samakan jalur biner yang dijalankan dengan hasil kompilasi.
- Hitung tiga perintah dasar per jendela: latar item, ikon aplikasi, dan penanda status; glyph label tetap dihitung terpisah.
- Tambahkan pengujian kapasitas satu slot di bawah kebutuhan agar renderer menolak buffer terlalu kecil dengan status yang benar.

## Validasi
Workflow menggunakan Clang C11, peringatan ketat, AddressSanitizer, dan UndefinedBehaviorSanitizer. Kelulusan hanya dinyatakan setelah hasil GitHub Actions tersedia.
