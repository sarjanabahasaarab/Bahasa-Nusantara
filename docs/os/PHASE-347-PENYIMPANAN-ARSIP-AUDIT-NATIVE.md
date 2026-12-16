# Fase 347 — Penyimpanan Arsip Audit Native

## Implementasi
- Penyimpanan arsip POSIX Linux/macOS di direktori privat milik proses host (0700); setiap arsip wajib file reguler privat (0600).
- Penulisan arsip: file sementara eksklusif, tulis + fsync, hard-link eksklusif ke nama hash, lalu fsync direktori. Nama yang sama hanya idempoten jika isi persis sama.
- Daftar dibatasi 200 arsip; nama file memakai pola yang ditentukan dan symlink/izin terbuka ditolak.
- Operasi jurnal atomik mengosongkan dan memulihkan jurnal melalui file sementara, fsync, rename, dan fsync direktori.
- Pemulihan jurnal hanya boleh dilakukan jika file aktif tidak ada atau berukuran nol; file yang berisi data tidak pernah ditimpa.

## Batasan
Modul ini adalah adapter penyimpanan POSIX. Windows tetap fail-closed sampai adapter ACL NTFS dibuat. Host executable wajib memilih direktori arsip yang tetap dan terlindungi. Retensi otomatis/penghapusan arsip dan pemulihan lintas platform belum diaktifkan. SHA-256 arsip mendeteksi korupsi, bukan tanda tangan anti-pemalsuan terhadap administrator/root.
