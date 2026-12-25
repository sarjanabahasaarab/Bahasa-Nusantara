# Phase 583 — Mount filesystem v3 dengan recovery terbatas

## Implementasi

- Membaca dan memvalidasi superblock v3 CRC pada block 0.
- Mensyaratkan block device yang diberikan adalah slice partisi: total block perangkat harus sama persis dengan total block pada superblock. Semua LBA tetap partition-relative.
- Memulihkan journal multi-target lebih dahulu menggunakan scoped allowlist yang hanya mencakup bitmap, inode table, directory region, dan data. Superblock dan journal tidak pernah menjadi target replay. Header kosong harus seluruhnya zero; magic journal v1 atau header tidak dikenal ditolak.
- Memuat bitmap dan memastikan seluruh metadata sampai data_start telah dialokasikan, termasuk padding bit.
- Memuat inode v2 ke candidate table, memverifikasi root directory, lalu memastikan extent map hanya berada di data region, seluruh block extent telah dialokasikan pada bitmap, dan extent map tidak saling overlap.
- Memuat directory record berbasis inode v2 dengan candidate buffer dan memublikasikan mount/inode/namespace hanya setelah seluruh tahap berhasil.
- Menambahkan tes mock block-device untuk mount sukses, record direktori rusak, bitmap metadata hilang, pointer extent map dan data extent yang invalid/tidak dialokasikan, overlap dengan metadata, file nonempty tanpa map, journal target di luar allowlist, dan replay transaksi direktori yang sah.

## Batas cakupan

- Jalur mount ini read-only kecuali replay redo journal yang memang merupakan pemulihan transaksi yang telah committed.
- Belum ada formatter v3 atau pembuatan root inode/directory pada disk.
- Belum ada file-data read/write API, allocator persistence, fsck, power-loss hardware testing, atau installer yang mengisi root filesystem.
- Durability tetap bergantung pada flush callback driver block device yang benar-benar membuat write stabil pada media.
- Mount mensyaratkan device partition-relative. Jangan berikan whole-disk device jika superblock berada pada awal partisi yang memiliki offset.

## Kriteria sebelum formatter

Formatter harus menulis superblock, bitmap, inode root, directory records, dan journal dengan urutan write/flush/readback yang konsisten dengan layout ini. Uji harus memakai disk image sekali pakai dan fault injection; tidak ada operasi format otomatis pada perangkat pengguna.
