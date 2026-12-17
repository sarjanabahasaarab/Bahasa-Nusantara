# Phase 520 — Build dan Validasi ISO PC NUSANTARA OS

## Status dan ruang lingkup

Phase ini menyiapkan jalur build dan pemeriksaan ISO bootable untuk PC **x86_64**. ISO memuat kernel Multiboot2 dan bootloader GRUB. Jika paket modul GRUB UEFI tersedia, katalog El Torito wajib memuat entri BIOS dan UEFI.

**Penting:** hasil Phase 520 adalah image bootable untuk validasi kernel, bukan installer sistem penuh. Jangan menghapus, memformat, atau memasang ke disk komputer pengguna berdasarkan image ini. Alur installer, partisi, pemulihan, dan instalasi root filesystem harus diselesaikan serta diuji pada phase lanjutan sebelum rilis instalasi dinyatakan siap.

ISO PC x86_64 juga bukan image untuk tablet ARM64 atau ponsel. Perangkat tersebut membutuhkan image, boot chain, driver, dan proses instalasi tersendiri.

## Build lokal

Pada Debian/Ubuntu, siapkan Node.js 22, dependensi proyek, toolchain kernel, serta GRUB BIOS/UEFI:

```bash
sudo apt-get update
sudo apt-get install -y clang lld llvm gcc nasm make \
  grub-common grub-pc-bin grub-efi-amd64-bin xorriso mtools
npm ci
```

Bangun kernel dan ISO:

```bash
./scripts/build-kernel artifacts/phase520/nusantara-kernel.elf
NUSANTARA_REQUIRE_UEFI=1 ./scripts/make-iso \
  artifacts/phase520/nusantara-kernel.elf \
  artifacts/phase520/nusantara-os.iso
```

Skrip akan:
- menyelesaikan path relatif dari root repository;
- menolak kernel yang tidak lolos `grub-file --is-x86-multiboot2`;
- memeriksa tool dan aset branding yang diperlukan;
- mewajibkan modul GRUB `x86_64-efi` saat `NUSANTARA_REQUIRE_UEFI=1`;
- memeriksa katalog boot El Torito BIOS dan UEFI pada ISO hasil build;
- menjalankan ISO yang sama melalui QEMU dari CD-ROM virtual dan memverifikasi sentinel kernel `NUSANTARA_KERNEL_BOOT_OK` pada UART serial;
- menyimpan log boot serial dan memasukkannya ke daftar checksum SHA-256.

## Artifact CI

Workflow **NUSANTARA OS — ISO Release Hardening (Phase 520)** mengunggah artifact bernama `nusantara-os-phase520-pc-iso` setelah semua langkah validasi berhasil. Artifact berisi:
- `nusantara-os.iso`;
- `nusantara-kernel.elf`;
- `el-torito-report.txt`;
- `SHA256SUMS`.

Unduh artifact dari halaman Actions untuk run yang sukses, lalu ekstrak ZIP sebelum memeriksa checksum.

## Membuat USB bootable dengan Rufus (untuk pengujian saja)

1. Gunakan USB kosong; proses penulisan akan menghapus isi USB.
2. Buka Rufus dan pilih USB pada **Device**.
3. Pilih file `nusantara-os.iso` pada **Boot selection**.
4. Untuk PC UEFI gunakan skema partisi GPT; untuk PC BIOS/Legacy gunakan MBR.
5. Biarkan pengaturan filesystem yang direkomendasikan Rufus, lalu mulai penulisan.
6. Jika Rufus menanyakan mode penulisan, pilih mode ISO yang direkomendasikan untuk image ini.
7. Boot dari USB melalui boot menu firmware komputer.

Dukungan Secure Boot belum dinyatakan tersertifikasi. Jika firmware menolak boot karena kebijakan Secure Boot, jangan menganggap image telah mendukung Secure Boot; status dukungannya harus dibuktikan melalui rantai boot bertanda tangan pada phase terpisah.

## Kriteria sebelum disebut installer siap pakai

- Installer interaktif dengan konfirmasi eksplisit sebelum operasi disk.
- Deteksi disk/partisi yang benar dan perlindungan terhadap disk sistem yang sedang berjalan.
- Skema partisi BIOS dan UEFI yang diuji.
- Penyalinan root filesystem dan konfigurasi bootloader ke disk target.
- Penanganan kegagalan, rollback, dan media pemulihan.
- Boot pertama dari disk hasil instalasi yang dibuktikan melalui QEMU dan perangkat fisik.
- Pengujian data non-destruktif serta checksum release yang dapat diverifikasi.
