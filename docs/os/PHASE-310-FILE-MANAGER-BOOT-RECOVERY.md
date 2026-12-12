# Fase 310 — Pemulihan Sistem Berkas saat Boot

Fase ini menambahkan gerbang mount untuk File Manager ARM64. Volume baru dianggap siap setelah seluruh langkah pemulihan dan pemeriksaan selesai.

## Urutan mount
1. Baca dan validasi superblock (magic, versi, CRC, dan tata letak).
2. Jalankan pemulihan redo journal dari transaksi gabungan metadata + extent + bitmap.
3. Periksa root directory, bentuk path, parent directory, duplikasi metadata, dan jenis entri.
4. Periksa bit blok reserved dan area bitmap.
5. Periksa setiap extent: batas volume, blok reserved, alokasi bitmap, ukuran file, dan tumpang tindih.
6. Baru setel `mounted=1`. Kegagalan pada tahap mana pun membiarkan volume tidak ter-mount.

## Berkas
- `file-manager-boot-recovery-v1.h/.c`
- `pengujian/os/uji_arm64_file_manager_boot_recovery_fase310.c`
- `.github/workflows/arm64-file-manager-boot-recovery-phase310.yml`

## Batasan
Ini masih lapisan mount berbasis callback dan storage abstraction. Driver eMMC/NVMe/SD, tabel partisi, FAT atau filesystem produksi, serta pengujian boot pada perangkat fisik belum tersedia. Pemulihan snapshot mengikuti format transaksi Fase 309; format ini belum menjadi filesystem interoperabel.
