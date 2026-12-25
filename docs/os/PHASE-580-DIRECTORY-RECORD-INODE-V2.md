# Phase 580 — Loader directory record berbasis inode v2

## Perubahan

- Menambahkan loader record direktori 88-byte yang memvalidasi parent dan child melalui tabel inode v2.
- Memvalidasi seluruh slot inode, jumlah slot terpakai, record reserved bytes, nama, referensi inode, tipe parent, duplikasi nama, dan kapasitas tabel.
- Menggunakan candidate table caller-owned yang terpisah. Tabel direktori live hanya diterbitkan setelah seluruh record lolos validasi.
- Menambahkan tes strict C dan workflow khusus.

## Kompatibilitas

Format record 88-byte tidak diubah. Loader lama yang menggunakan inode v1 tetap tersedia. Loader baru secara eksplisit menggunakan inode v2, sesuai kontrak superblock v3.

## Batas keselamatan

Ini belum menjadi mount filesystem v3. Caller tetap harus memvalidasi layout region direktori terhadap superblock v3, melakukan journal recovery terlebih dahulu, dan memastikan buffer candidate terpisah. Tidak ada I/O atau operasi destruktif dalam loader ini.
