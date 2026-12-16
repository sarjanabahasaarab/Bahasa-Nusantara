# Fase 345 — Adapter Filesystem Audit Native

## Implementasi
- Menambahkan adapter filesystem Node untuk Linux/macOS yang dapat dipakai proses host.
- Direktori jurnal dibuat dengan mode POSIX 0700; file jurnal dibuat dengan mode 0600.
- Menolak komponen symbolic link, file non-reguler, kepemilikan yang tidak sesuai, dan izin grup/publik.
- Penulisan memakai `O_APPEND`, `O_NOFOLLOW` jika tersedia, lalu `fsync` melalui `FileHandle.sync()`.
- Bootstrap host dapat menerima `lokasiJurnalAudit` absolut yang ditentukan konfigurasi executable host, bukan renderer.
- Status audit memeriksa integritas jurnal sekaligus izin filesystem adapter.

## Batas platform dan keamanan
Adapter ini khusus POSIX (Linux/macOS). Windows harus memasok adapter terpisah yang memeriksa ACL NTFS; tidak ada fallback yang menganggap izin aman. Direktori induk yang dipilih administrator host tetap harus berada pada volume tepercaya. Hash chain mendeteksi perubahan isi, tetapi bukan tanda tangan anti-pemalsuan terhadap administrator/root yang dapat mengganti seluruh jurnal. Rotasi dan backup terkelola belum termasuk fase ini.
