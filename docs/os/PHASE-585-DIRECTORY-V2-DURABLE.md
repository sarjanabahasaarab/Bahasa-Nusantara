# Phase 585 — Persistensi directory v2 dengan redo journal

## Implementasi

- Menambahkan serialisasi seluruh directory table ke fixed-size directory region v3.
- Memvalidasi inode table, uniqueness inode number, parent directory, child references, nama, duplikasi nama per parent, dan count sebelum menulis.
- Mengemas record 88-byte dan zero-fill seluruh slot/padding yang tidak terpakai.
- Menulis directory region sebagai satu target transaksi multi-block melalui durable redo journal v2.
- Menggunakan urutan persistensi journal yang sudah disediakan: payload + flush, committed header + flush, home region + flush, clear header + flush.
- Menambahkan mock-disk fault injection: kegagalan home write menyisakan committed journal dan scoped recovery dapat replay ulang transaksi secara idempotent.

## Kontrak dan batas

- Operasi hanya mengubah directory region. Semua inode parent/child harus sudah durable dan tersedia sebelum pemanggilan.
- Bitmap, inode table, file data, dan directory table in-memory tidak dimutasi oleh fungsi ini.
- Sequence non-zero harus dikelola monotonik oleh lapisan transaksi filesystem yang memanggil API.
- Directory region harus muat di payload journal (journal blocks dikurangi satu header block).
- Keandalan power-loss bergantung pada write ordering, atomicity header block, dan flush driver yang benar-benar stabil di media.
- Belum merupakan create/unlink/rename end-to-end; operasi tersebut memerlukan koordinasi inode table + bitmap + directory region dalam satu transaksi.
