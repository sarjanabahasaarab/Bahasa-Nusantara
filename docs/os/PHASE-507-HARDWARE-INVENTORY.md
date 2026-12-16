# Fase 507 — Manajemen Perangkat Keras

## Hasil
- Menambahkan halaman Perangkat Keras ke Pusat Pengaturan.
- Membaca inventaris melalui kontrak opsional `nusantaraNative.perangkat.bacaInventaris()`.
- Memvalidasi struktur, jumlah item, identitas, nama, kategori, dan panjang metadata.
- Menampilkan produsen, model, status, dan driver hanya jika dilaporkan host.

## Batasan penting
Kontrak ini belum menjadi driver atau enumerator perangkat native. Tanpa implementasi host, UI menyatakan layanan belum tersedia dan tidak membuat daftar perangkat palsu. Instalasi/pembaruan driver, firmware, pemindaian bus, dan perubahan status perangkat belum dilakukan.

## Pengujian
`pengujian/desktop/uji_inventaris_perangkat_fase507.ts` memeriksa data valid, item rusak, input non-objek, bentuk daftar salah, dan batas jumlah perangkat.
