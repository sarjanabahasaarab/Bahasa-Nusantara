# Fase 408 — Pemilih paket native dan SHA-256

## Implementasi
- Dialog pemilihan berkas GTK native, hanya berkas lokal.
- Membuka berkas dengan \`O_NOFOLLOW | O_CLOEXEC\`; menolak symlink dan berkas non-reguler.
- Membatasi ukuran berkas 1 byte sampai 4 GiB.
- Menghitung SHA-256 dari descriptor yang dibuka, bukan menerima path atau hash dari renderer.
- Memeriksa identitas inode, ukuran, waktu modifikasi/perubahan, dan total byte sebelum menerima hasil.
- Tidak mengirim nama atau path berkas ke antarmuka.

## Batas keamanan
Fase ini hanya menghasilkan bukti pemeriksaan berkas. Ia belum memverifikasi tanda tangan penerbit, belum mengikat bukti ke manifest tepercaya, belum menyediakan trust store, otorisasi administrator, audit persisten, staging/rollback, dan tidak memasang atau menghapus paket. Bridge WebKit yang ada juga belum menjadi batas keamanan bagi proses renderer yang sepenuhnya terkompromi; integrasi produksi masih memerlukan autentikasi kapabilitas host yang kuat.
