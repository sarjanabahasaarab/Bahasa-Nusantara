# Phase 586 — Atomic metadata transaction filesystem v3

## Implementasi

- Menambahkan coordinator transaksi yang menggabungkan image bitmap, inode table, dan directory region sebagai tiga target redo journal v2.
- Memvalidasi geometri partition-relative, ukuran image block-rounded, bit reservasi metadata, padding bitmap, dan kapasitas journal sebelum menulis.
- Menolak alias antar-image, payload scratch, dan journal-header scratch.
- Menggunakan satu transaksi journal multi-target: payload + flush, COMMITTED header + flush, tiga home writes + flush, clear header + flush.
- Menambahkan fault-injection test yang sengaja menggagalkan home write inode table setelah bitmap ditulis; scoped recovery kemudian mengulang ketiga target dan membersihkan header.

## Kontrak dan batas

- Image inode table dan directory region harus sudah dikodekan dan divalidasi oleh caller; coordinator ini mengatur atomic persistence, bukan semantic serialization.
- File data dan extent-map blocks harus sudah ditulis dan di-flush sebelum metadata transaction. Jika metadata commit gagal sebelum COMMITTED, blok data yang telah ditulis dapat menjadi orphan/leak; fsck atau garbage collection diperlukan.
- Journal harus memuat seluruh target image plus satu header block. Dengan layout directory v3 saat ini, ukuran journal default 12 block tidak cukup untuk transaksi bitmap + inode table + directory; layout harus direncanakan dengan journal lebih besar.
- Superblock tidak pernah menjadi target transaksi. Formatter dan perubahan layout tetap merupakan operasi terpisah yang memerlukan destructive authorization.
- Atomicity saat power loss bergantung pada atomic header block dan flush driver yang benar-benar stabil pada media.
