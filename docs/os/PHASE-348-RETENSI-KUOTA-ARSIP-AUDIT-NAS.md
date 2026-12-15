# Fase 348 — Kebijakan Retensi dan Kuota Arsip Audit NAS

## Implementasi
- Kebijakan retensi hanya berasal dari konfigurasi executable host tepercaya; renderer tidak dapat mengubah kuota.
- Batas kebijakan: 1–200 arsip dan 1 byte–1 GiB total. Kebijakan tidak aktif bila host tidak mengonfigurasikannya.
- Host memverifikasi seluruh arsip dan jurnal sebelum menyusun rencana penghapusan. Satu arsip rusak, symlink, pemilik/izin salah, atau metadata tidak valid membatalkan seluruh operasi.
- Arsip tertua dihapus lebih dahulu. Arsip terbaru selalu dipertahankan; bila arsip terbaru sendiri melampaui kuota, operasi ditolak.
- Penghapusan hanya berjalan melalui perintah administrator eksplisit, bukan otomatis saat aplikasi berjalan. Adapter POSIX memeriksa ulang file privat sebelum unlink dan melakukan fsync direktori.
- Pengaturan menampilkan jumlah/ukuran arsip dan kuota yang dikonfigurasi host.

## Batasan
- Dukungan native tetap Linux/macOS; Windows fail-closed sampai adapter ACL NTFS tersedia.
- Kebijakan harus dikonfigurasi oleh executable host melalui `kebijakanRetensiAudit`; belum ada editor kebijakan renderer.
- Tidak ada ekspor ke lokasi sembarang, penghapusan otomatis berkala, atau proteksi terhadap administrator/root yang mengganti seluruh arsip. Ekspor aman menjadi fase terpisah.
