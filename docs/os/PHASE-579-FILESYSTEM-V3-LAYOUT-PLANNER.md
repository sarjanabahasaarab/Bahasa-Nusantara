# Phase 579 — Perencana layout metadata filesystem v3

## Tujuan

Menyusun kontrak geometri metadata yang mengikat superblock (slot 0), bitmap, tabel inode, record direktori, journal, dan awal area data dalam satu hasil perencanaan. Ini merupakan langkah perencanaan terpisah dari filesystem v2 agar format lama tidak berubah diam-diam.

## Layout yang direncanakan

Semua LBA relatif terhadap partisi filesystem:

1. Block 0: slot superblock v3 (encoding dan mount belum diimplementasikan).
2. Bitmap: dimulai pada block 1 dan mencakup seluruh block partisi.
3. Tabel inode: setelah bitmap.
4. Region directory record: setelah tabel inode, berisi record tetap 88 byte. Planner memilih jumlah block minimum agar kapasitas region tepat terbagi oleh ukuran record.
5. Journal: setelah region direktori, sedikitnya dua block untuk header dan sekurangnya satu block payload.
6. Data: setelah seluruh metadata di atas.

Planner menghasilkan lokasi dan kapasitas, memeriksa overflow, ukuran blok, minimum journal, kapasitas inode, dan kontinuitas region. Output tidak diterbitkan jika validasi gagal.

## Batas cakupan dan keselamatan

- Implementasi ini murni; tidak membaca atau menulis perangkat.
- Belum ada encoder/decoder superblock v3, formatter, mount v3, recovery journal yang terikat layout, atau migrasi v2.
- Planner tidak mengotorisasi penghapusan data dan tidak memilih target disk.
- Tidak boleh mengklaim filesystem v3 dapat dipasang sebelum encoder, mount, directory loading, journal recovery, dan pengujian power-loss tersedia.
- Formatter mendatang wajib memeriksa identitas partisi, batas LBA, bitmap metadata, urutan write/flush/readback, serta kegagalan parsial.

## Validasi

Tes C dikompilasi dengan `-std=c11 -Wall -Wextra -Werror -pedantic` dan mencakup ukuran block 512/4096, kapasitas directory record, minimum journal, input invalid, overflow, output immutability, serta validasi region yang dimodifikasi.
