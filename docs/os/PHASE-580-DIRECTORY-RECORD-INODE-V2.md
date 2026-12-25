# Phase 580 — Loader directory record berbasis inode v2

## Perubahan

- Menambahkan decoder record direktori 88-byte yang memvalidasi parent dan child melalui tabel inode v2.
- Memvalidasi seluruh slot inode, okupansi/count, metadata inode, reserved bytes, nama, referensi inode, tipe parent, duplikasi, dan kapasitas.
- Menggunakan candidate table caller-owned yang terpisah. Tabel direktori live hanya diterbitkan setelah seluruh record lolos validasi.
- Menambahkan wrapper I/O read-only untuk region direktori dan tes block-device mock. Jumlah block yang dibaca hanya diterbitkan setelah decode sukses.
- Menambahkan tes C strict dan workflow khusus.

## Kompatibilitas

Format record 88-byte tidak diubah. Loader lama yang menggunakan inode v1 tetap tersedia. Loader baru secara eksplisit menggunakan inode v2, sesuai kontrak superblock v3.

## Batas keselamatan

Ini belum menjadi mount filesystem v3. Caller tetap harus memvalidasi lokasi dan kapasitas region direktori terhadap superblock v3, melakukan journal recovery terlebih dahulu, dan menyediakan candidate buffer terpisah. Tidak ada I/O tulis atau operasi destruktif dalam loader ini.
