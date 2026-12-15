# Fase 513 — Pemilih Aplikasi Bawaan Native

- Mengganti masukan ID manual dengan pemilih aplikasi yang mengambil katalog langsung dari host native.
- Host menerima jenis berkas/protokol dan hanya boleh mengembalikan aplikasi yang benar-benar terpasang serta kompatibel.
- Data katalog divalidasi: ID aman, nama, versi, jenis yang dikenal, kecocokan jenis yang diminta, batas jumlah, dan ID unik.
- Sebelum mengubah asosiasi, layanan meminta ulang katalog untuk memeriksa bahwa ID masih tersedia dan mendukung jenis tersebut.
- Jika kontrak katalog tidak tersedia, respons tidak valid, atau aplikasi tidak ditemukan, perubahan ditolak secara tertutup (fail-closed).

## Batasan operasional

Fase ini menyediakan kontrak, validasi, antarmuka pemilih, dan pengujian layanan. Dialog sistem operasi, inventaris paket, pemeriksaan izin, serta penerapan asosiasi nyata tetap harus diimplementasikan dan diamankan oleh host native. Tidak ada daftar aplikasi contoh yang ditampilkan sebagai instalasi nyata.
