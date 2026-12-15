# Fase 308 — Penghapusan Berkas dan Pengembalian Blok

Menambahkan koordinator transaksi yang menyiapkan tiga kandidat perubahan sekaligus: metadata berkas, tabel extent, dan bitmap allocator. Sebelum commit, modul memvalidasi bahwa path adalah berkas, extent tersedia, rentang tidak tumpang tindih, blok bukan blok cadangan, semua blok masih dialokasikan, dan jumlah blok sesuai ukuran berkas.

Callback commit dipanggil tepat satu kali dengan ketiga kandidat. Struktur aktif di RAM baru diperbarui setelah callback sukses. Jika callback gagal, metadata, extent, dan bitmap aktif tetap tidak berubah.

PENTING: callback wajib menyimpan ketiga kandidat sebagai satu transaksi atomik dan tahan crash, misalnya melalui satu record redo-journal yang memuat seluruh payload. Callback mock pada pengujian hanya memvalidasi kontrak kegagalan/keberhasilan, bukan membuktikan ketahanan daya pada perangkat nyata. Belum ada integrasi callback ke jurnal produksi, driver eMMC/NVMe/SD, atau recovery boot yang membaca ketiga struktur tersebut.
