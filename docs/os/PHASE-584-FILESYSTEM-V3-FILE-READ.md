# Phase 584 — Pembacaan file read-only pada filesystem v3

## Perubahan

- Menambahkan API pembacaan satu file reguler penuh melalui inode v2 yang sudah dimuat.
- Memvalidasi status mount, geometri partisi, tabel inode, pointer extent-map, dan buffer sebelum I/O.
- Memuat extent map, memastikan metadata map dan setiap data block berada di data region serta allocated pada bitmap mount.
- Menolak extent file yang overlap dengan metadata extent map.
- Menggunakan file-data reader yang sudah ada untuk membaca blok dan mengembalikan byte file.
- Output `bytes_read` hanya diterbitkan ketika pembacaan sukses; bila perangkat gagal di tengah proses, caller harus membuang buffer output parsial.

## Batas cakupan

- API ini read-only dan membaca satu file penuh; belum mendukung offset/seek, direktori sebagai file data, write, create, truncate, delete, atau fsync.
- Konsistensi bergantung pada mount yang valid dan tidak dimutasi secara bersamaan.
- Ini belum menyediakan rootfs deployment atau installer.
