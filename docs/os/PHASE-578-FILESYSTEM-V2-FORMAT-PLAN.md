# Phase 578 — Perencana geometri filesystem v2

## Hasil
- Menambahkan perencana murni untuk geometri filesystem v2 di dalam partisi yang dipilih.
- Menentukan superblock pada blok relatif 0, bitmap setelahnya, tabel inode v2 berikutnya, lalu awal area data.
- Menghitung kapasitas bitmap dengan pembulatan aman dan memeriksa overflow, ukuran blok, kapasitas inode, serta validitas superblock.
- Output hanya diterbitkan setelah seluruh validasi berhasil; output lama tetap utuh jika input tidak valid.

## Batas keselamatan dan cakupan
Ini **bukan formatter** dan tidak melakukan I/O, menulis disk, menghapus data, atau memilih partisi. Semua LBA relatif terhadap partisi filesystem, bukan disk penuh. Tahap selanjutnya harus membangun writer yang memerlukan otorisasi target terpisah, batas partisi eksplisit, flush dan readback, serta pengujian kegagalan parsial sebelum format sungguhan diaktifkan.
