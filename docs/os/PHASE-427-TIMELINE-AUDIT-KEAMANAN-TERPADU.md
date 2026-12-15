# Fase 427 — Timeline Audit Keamanan Terpadu

## Tujuan
Menampilkan beberapa aktivitas keamanan terbaru langsung di Pusat Keamanan, memakai adapter riwayat audit NAS yang sudah ada dari Fase 344. Tidak dibuat jurnal kedua dan tidak ada endpoint mutasi baru.

## Perilaku
- Membaca maksimal 100 entri dari host melalui `nusantaraNative.nas.riwayatAudit`.
- Memvalidasi versi API, jenis tindakan, hasil, alasan, waktu, dan ID aplikasi melalui adapter yang sudah ada.
- Menampilkan maksimal lima catatan terbaru: pemeriksaan paket, pemasangan, dan penghapusan.
- Menampilkan status tidak tersedia dan daftar kosong jika host menolak akses, data rusak, atau layanan tidak tersedia.
- Tetap mempertahankan halaman riwayat lengkap untuk arsip, ekspor, retensi, dan pemulihan.

## Batasan
Riwayat ini hanya mencakup operasi paket NAS yang dicatat host. Ini bukan audit seluruh sistem, tidak merekam perubahan DNS, firewall, antivirus, atau trust store kecuali host sudah memasukkannya ke jurnal yang sama. Panel ini baca-saja dan tidak mengubah catatan.

## Pengujian
Skrip `pengujian/desktop/uji_timeline_audit_keamanan_fase427.ts` memeriksa data valid, daftar kosong, akses ditolak, tindakan tak dikenal, waktu tidak valid, ID tidak aman, exception host, versi API salah, dan batas jumlah entri.
