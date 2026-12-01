# Phase 154 — Parser FDT simple-framebuffer

## Implementasi
- Menelusuri token struktur FDT v17 dengan batas panjang blok dan kedalaman node.
- Mencari satu node dengan compatible list yang memuat `simple-framebuffer`.
- Membaca `reg` memakai jumlah address/size cells dari parent node.
- Memvalidasi status, width, height, stride, format 32-bit, ukuran rentang dan overflow melalui kontrak Phase 153.
- Menghasilkan reservasi halaman melalui helper Phase 98/99.

## Keamanan dan batasan
Parser menolak blob rusak, node duplikat, tuple reg ambigu, format tidak didukung, node nonaktif, dan descriptor tidak lengkap. Rentang tetap harus diverifikasi sebagai RAM oleh integrasi PMM; parser tidak memasukkan rentang MMIO ke allocator.

Tahap ini hanya penemuan metadata. Belum menghubungkan hasil ke jalur boot produksi, belum memetakan alamat virtual framebuffer, dan belum menulis piksel ke perangkat.
