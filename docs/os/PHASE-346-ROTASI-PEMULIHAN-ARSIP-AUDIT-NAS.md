# Fase 346 — Rotasi, Pemulihan, dan Arsip Audit NAS

## Yang ditambahkan
- Format arsip NAS versi 1 dengan SHA-256, ukuran byte, jumlah entri, dan waktu pembuatan.
- Verifikasi arsip membatasi ukuran dan jumlah entri serta menolak perubahan isi.
- Rotasi berurutan aman: verifikasi jurnal aktif → simpan arsip secara atomik → baca ulang dan verifikasi arsip → baru kosongkan jurnal aktif.
- Nama arsip deterministik berdasarkan hash isi; host dapat menerapkan penyimpanan eksklusif/idempoten sehingga percobaan ulang setelah crash tidak membuat salinan berbeda.
- Pemulihan ekor jurnal hanya membuang fragmen terakhir yang tidak diakhiri newline. Baris lengkap yang rusak tetap ditolak dan tidak dihapus otomatis.
- Batas default arsip 8 MiB dan 50.000 entri; batas dapat diperkecil host.

## Kontrak integrasi host
Modul ini menyediakan orkestrasi dan validasi. Executable host tetap wajib memasok operasi filesystem atomik untuk menyimpan arsip dan mengosongkan jurnal, memakai direktori privat yang telah dilindungi Fase 345. Implementasi konkret POSIX/NTFS, daftar arsip pada Pengaturan, retensi, dan pemulihan otomatis saat startup belum diaktifkan oleh fase ini.

## Batas keamanan
SHA-256 mendeteksi korupsi/perubahan arsip, bukan tanda tangan anti-pemalsuan terhadap administrator/root yang dapat mengganti arsip dan metadata sekaligus. Untuk jaminan tersebut dibutuhkan kunci penandatanganan yang disimpan di luar direktori jurnal, misalnya fasilitas kunci perangkat keras OS.
