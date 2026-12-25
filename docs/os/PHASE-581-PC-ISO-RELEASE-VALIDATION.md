# Phase 581 — Validasi ISO PC terisolasi

Workflow ini menyediakan jalur validasi ISO PC terpisah dari Phase 520 yang saat ini gagal sebelum menghasilkan job.

## Gerbang otomatis

- Instal toolchain kernel, GRUB BIOS/UEFI, xorriso, mtools, dan QEMU.
- Jalankan regresi skrip ISO dan tes enumerasi PCI native.
- Build kernel x86_64 dan ISO dengan dukungan UEFI diwajibkan oleh build script.
- Periksa Multiboot2, El Torito report, dan checksum.
- Boot ISO dalam QEMU dan wajib menemukan sentinel `NUSANTARA_KERNEL_BOOT_OK`.
- Simpan ISO, kernel, laporan El Torito, log serial, checksum, dan metadata commit sebagai artifact.

## Batas bukti

Kelulusan workflow membuktikan build dan boot pada konfigurasi QEMU yang dijalankan. Itu tidak membuktikan instalasi permanen ke SSD/HDD, boot pada PC fisik, kompatibilitas semua BIOS/UEFI, atau dukungan tablet/ponsel. Hasil artifact harus dibedakan dari ISO installer produksi.
