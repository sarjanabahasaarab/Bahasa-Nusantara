# Phase 571 — Perencana tata letak GPT installer

## Tujuan

Menghitung tata letak disk target PC x86_64 untuk satu skema GPT yang mendukung jalur boot BIOS dan UEFI:

1. BIOS Boot — partisi kecil khusus GRUB BIOS pada disk GPT.
2. EFI System — partisi sistem EFI.
3. Root — ruang sistem NUSANTARA OS.

Perencana memakai ukuran sektor 512 atau 4096 byte, metadata GPT primer/cadangan, dan penyelarasan default 1 MiB. Semua rentang menggunakan LBA inklusif dan bilangan `bigint`.

## Batas keselamatan

Modul `gpt-install-layout.ts` hanya fungsi perhitungan. Ia tidak menerima `BlockDevice`, tidak memanggil `writeBlocks`, tidak memformat filesystem, tidak menyalin rootfs, dan tidak menginstal bootloader. Tidak ada operasi disk destruktif pada Phase 571.

Rencana ini bukan bukti perangkat fisik sudah dapat ditulis. Implementasi penulis GPT harus menunggu verifikasi driver block-device nyata, proteksi disk sistem, pemilihan target eksplisit, konfirmasi destruktif, flush, dan uji pemulihan.

## Uji

```bash
npx tsx pengujian/os/uji_gpt_install_layout_fase571.ts
npx tsc --noEmit --target ES2022 --module ESNext --moduleResolution bundler --skipLibCheck --strict --types node src/runtime/os/storage/gpt-install-layout.ts
```

## Belum termasuk

- Menulis GPT primer dan cadangan.
- Membuat FAT32 pada EFI System dan filesystem root.
- Menyalin root filesystem.
- Menginstal konfigurasi/berkas bootloader BIOS dan UEFI.
- Menguji install-to-disk dan boot-from-disk melalui QEMU.
