# Phase 723 — Rilis ISO PC dengan aset tahan lama

## Tujuan
Menyediakan kanal rilis tahan lama untuk artefak ISO PC yang dibangun ulang dari tag sumber eksplisit. Artefak Actions biasa memiliki masa retensi terbatas; aset GitHub Release tetap tersedia sampai rilis dihapus atau repositori berubah kebijakan.

## Cara menerbitkan
1. Pastikan commit rilis berada di `main` dan seluruh CI wajib lulus.
2. Buat dan push tag versi dengan pola `pc-vX.Y.Z` pada commit tersebut.
3. Workflow `.github/workflows/pc-iso-durable-release.yml` membangun kernel dan ISO dari tag, memeriksa katalog BIOS/UEFI, menjalankan regresi installer, dan boot QEMU.
4. Hanya jika seluruh langkah lulus, workflow menerbitkan ISO, kernel, checksum, metadata commit/tag, laporan El Torito, dan log QEMU sebagai aset GitHub Release.
5. Verifikasi checksum setelah mengunduh ISO. Jangan gunakan ISO dari build yang gagal atau tidak memiliki manifest.

## Batas klaim
Phase 723 memperbaiki distribusi artefak agar tidak bergantung pada retensi Actions. Ini **tidak** mengubah ISO bootable menjadi installer permanen. Baseline ISO masih memuat seed metadata, bukan root filesystem lengkap dengan `/init`; skrip installer bootloader saat ini juga mensyaratkan partisi dan filesystem sudah dibuat. Instalasi end-to-end, boot-from-installed-rootfs, dan persistensi setelah reboot/power-loss masih harus ditutup.

Dukungan perangkat keras harus diterbitkan sebagai matriks perangkat yang benar-benar diuji. Tidak ada klaim “semua hardware” tanpa identitas perangkat, driver, dan hasil uji fisik yang dapat diulang.

## Aset rilis
- `nusantara-os-pc.iso`
- `nusantara-kernel.elf`
- `SHA256SUMS`
- `RELEASE-METADATA.txt`
- `el-torito-report.txt`
- `qemu-serial.log`

## Pengujian
Workflow tag menjalankan tes ISO, enumerasi PCI, regresi filesystem, installer bootloader loopback, build BIOS/UEFI, verifikasi checksum, dan boot QEMU sebelum memublikasikan aset.
