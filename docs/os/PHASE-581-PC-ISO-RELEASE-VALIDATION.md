# Phase 581 — Validasi ISO PC dan gerbang installer terpadu

Workflow ini menyediakan jalur validasi ISO PC terpisah dari Phase 520 yang sebelumnya gagal sebelum menghasilkan job.

## Gerbang otomatis

1. Instal toolchain kernel, GRUB BIOS/UEFI, xorriso, mtools, QEMU, utilitas partisi, dan OVMF.
2. Jalankan regresi skrip ISO, enumerasi PCI native, dan uji instalasi manifest NUSFS v3.
3. Bangun kernel native Multiboot2 dan ISO BIOS/UEFI.
4. Verifikasi format ELF, katalog boot El Torito, dan SHA-256.
5. Boot ISO di QEMU dan wajib menemukan sentinel `NUSANTARA_KERNEL_BOOT_OK`.
6. Pasang bootloader BIOS/UEFI pada disk loopback sementara dan jalankan uji boot QEMU.
7. Unggah ISO, kernel, laporan boot, bukti instalasi bootloader loopback, dan checksum sebagai satu artefak.

Uji pemasangan bootloader menggunakan disk loopback sementara. Workflow tidak memformat atau menulis ke disk fisik pengguna.

## Batas sertifikasi

Lulus workflow ini berarti ISO kernel PC BIOS/UEFI dapat dibuat dan boot di QEMU, serta komponen rootfs NUSFS v3 dan bootloader yang diuji lolos regresi. Ini **belum** membuktikan installer interaktif lengkap, boot dari rootfs yang terpasang ke disk fisik, atau dukungan tablet/handphone. Klaim tersebut membutuhkan uji end-to-end instalasi dan reboot dari rootfs terpadu serta pengujian perangkat keras sasaran.
