# Perbaikan Regresi Desktop — Renderer dan Event Pump

Perubahan ini menyelaraskan ekspektasi uji lama dengan perilaku renderer setelah tiga kontrol jendela ditambahkan, dan dengan kebijakan fokus window manager saat jendela aktif ditutup.

- Uji renderer memeriksa warna bingkai jendela aktif pada indeks perintah yang benar.
- Uji event pump memastikan Alt+F4 menutup jendela aktif dan fokus berpindah ke jendela teratas berikutnya (bukan jendela paling bawah).
- Tidak mengubah perilaku runtime; hanya memperbaiki ekspektasi uji yang sudah tidak sesuai.
