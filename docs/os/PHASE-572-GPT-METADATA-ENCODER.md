# Phase 572 — Penyusun metadata GPT

## Hasil

Menyusun protective MBR, tabel entri primer/cadangan, serta header GPT primer/cadangan sebagai lima rentang byte yang eksplisit. CRC32 dihitung untuk tabel entri dan header. GUID ditulis memakai urutan byte campuran yang diwajibkan format GPT.

## Batas keselamatan

Modul hanya menghasilkan data byte di memori. Tidak mengimpor BlockDevice, tidak memanggil writeBlocks, tidak memformat partisi, dan tidak mengubah disk. Urutan daftar rentang bukan urutan penulisan yang direkomendasikan untuk installer produksi; transaksi penulisan, flush, verifikasi baca-balik, dan pemulihan harus dirancang serta diuji terpisah.

## Pengujian

Uji melakukan round-trip encoder ke parser GPT yang sudah ada untuk sektor 512 dan 4096 byte, termasuk pemeriksaan GUID, nama partisi, rentang LBA, protective MBR, serta kasus input tidak valid.

## Belum termasuk

Penulisan disk, filesystem, salinan rootfs, bootloader, pemulihan daya gagal, atau instalasi QEMU end-to-end.
