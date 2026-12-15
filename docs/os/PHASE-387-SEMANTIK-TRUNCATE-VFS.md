# Fase 387 — Semantik truncate pada VFS

## Masalah
Validasi QEMU x86_64 pada Fase 50 menemukan bahwa pembukaan berkas dengan mode `w` hanya menulis mulai offset nol tanpa menghapus sisa byte lama. Akibatnya, menulis `baru` ke berkas yang sebelumnya berisi `isi-rahasia` menghasilkan `baruraha`, bukan `baru`.

## Perubahan
- Tambahkan kemampuan opsional `truncate(path)` pada kontrak filesystem.
- Implementasikan pemotongan berkas reguler pada RamFS tanpa mengganti inode.
- Saat VFS membuka berkas yang sudah ada dengan mode `w`, VFS wajib berhasil melakukan truncate sebelum descriptor diberikan.
- Jika filesystem tidak menyediakan truncate, pembukaan mode `w` pada berkas yang sudah ada ditolak secara fail-closed.
- Tambahkan assertion ukuran nol segera setelah mode `w` dibuka.

## Semantik
- `w`: buat jika belum ada; jika sudah ada, kosongkan isi saat dibuka.
- `a`: tetap menulis di EOF meskipun offset descriptor dipindahkan.
- `r` dan `rw`: tidak mengubah isi saat dibuka.

## Verifikasi
Workflow GitHub Actions akan menjalankan ulang uji VFS capability dan validasi boot terkait. Hasil CI menjadi dasar status lulus; perubahan ini belum mengklaim pengujian perangkat fisik.
