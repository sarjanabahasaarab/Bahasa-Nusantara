# Fase 309 — Jurnal Persisten untuk Penghapusan Berkas

Menambahkan adapter penyimpanan transaksi gabungan. Metadata, peta extent, dan bitmap allocator diserialisasi dalam satu snapshot versi 1. Adapter menambahkan offset tujuan lalu menyerahkannya ke redo journal Phase 301. Dengan demikian jurnal menulis satu payload gabungan dan melakukan flush sesuai kontrak perangkat.

Fungsi pemulihan menjalankan journal recovery lalu membaca dan memecah snapshot ke struktur metadata, extent, dan bitmap.

Batasan: ini adalah adapter format dan recovery di atas callback block-storage yang sudah ada. Belum ada driver eMMC/NVMe/SD nyata atau pengujian power-cut perangkat fisik. Pemanggil wajib mengunci akses agar tidak ada mutasi bersamaan, menyediakan region journal/state yang tidak saling tumpang tindih, serta menyediakan buffer yang cukup. Format saat ini belum memiliki migrasi versi.
