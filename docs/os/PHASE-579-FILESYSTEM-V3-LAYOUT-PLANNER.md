# Phase 579 — Layout dan superblock filesystem v3

## Tujuan

Menyusun kontrak geometri metadata yang mengikat superblock (slot 0), bitmap, tabel inode, record direktori, journal, dan awal area data. Ini merupakan jalur format terpisah dari filesystem v2 agar format lama tidak berubah diam-diam.

## Layout yang direncanakan

Semua LBA relatif terhadap partisi filesystem:

1. Block 0: superblock v3 tetap 160 byte, little-endian, dengan CRC-32.
2. Bitmap: dimulai pada block 1 dan mencakup seluruh block partisi.
3. Tabel inode v2: setelah bitmap.
4. Region directory record: setelah tabel inode, berisi record tetap 88 byte. Planner memilih jumlah block minimum agar kapasitas region tepat terbagi oleh ukuran record.
5. Journal v2 multi-target: setelah region direktori, 12 block: satu block header dan 11 block payload agar satu region direktori lengkap dapat dijurnal sebagai satu transaksi.
6. Data: setelah seluruh metadata di atas.

Superblock menyimpan versi record inode, ukuran record direktori, versi journal, geometri dan kapasitas setiap region. Decoder memvalidasi magic, versi, CRC, reserved bytes, dan geometri sebelum menerbitkan output.

## Batas cakupan dan keselamatan

- Planner dan codec murni; tidak membaca atau menulis perangkat.
- Belum ada formatter, mount v3, pemulihan journal yang terikat layout, atau migrasi v2.
- Tidak mengotorisasi penghapusan data dan tidak memilih target disk.
- Tidak boleh mengklaim filesystem v3 dapat dipasang sebelum mount memuat namespace, journal recovery, allocator, dan root inode secara atomik.
- Formatter mendatang wajib memeriksa identitas partisi, batas LBA, bitmap metadata, urutan write/flush/readback, serta kegagalan parsial.

## Validasi

Tes C strict mencakup layout 512/4096, kapasitas directory record, minimum journal 12 block, invalid input, overflow, output immutability, round-trip superblock, CRC corruption, magic, versi dan reserved bytes.
