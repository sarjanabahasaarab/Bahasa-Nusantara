# Phase 638 — BIOS/UEFI disk bootloader installation

Adds a guarded Linux-host/live-environment helper for installing GRUB to an already-partitioned target disk. It does not create partitions or format filesystems.

The helper requires:
- A whole target disk and two distinct child partitions.
- A FAT32 boot/EFI System Partition.
- An existing root partition with a PARTUUID.
- A Multiboot2 x86 kernel ELF.
- BIOS Boot Partition (EF02) when installing BIOS GRUB to GPT.
- EFI System Partition (EF00) for UEFI mode.

Safety controls:
- Dry-run is the default; writes require `--apply` and an exact `--confirm-disk` match.
- Rejects mounted targets and the disk backing the running host root.
- Uses an exclusive lock.
- Backs up the disk's initial boot sectors, BIOS Boot Partition (when present), and a byte-exact image of the complete ESP before writes. Rollback restores raw partition images rather than reconstructing FAT contents from files.
- Attempts automatic restoration if installation fails. If the ESP cannot be unmounted, raw rollback writes are skipped rather than racing a mounted filesystem; the backup is retained and a critical manual-recovery warning is emitted.
- Installs UEFI removable fallback `EFI/BOOT/BOOTX64.EFI` without changing NVRAM boot entries.
- Verifies the Multiboot2 kernel, GRUB BIOS core image and EFI PE/COFF image.

The helper copies both the Multiboot2 kernel and the required `newc-070701` system-seed initramfs archive to the ESP. The GRUB entry passes the root partition PARTUUID and registers the seed archive as a Multiboot2 module named `nusantara-system-seed`. It does not format or populate the NUSFS root partition and does not make Secure Boot claims. The EFI binary is unsigned; Secure Boot must be disabled unless a separately trusted signing chain is provided.

CI creates a GPT loopback disk, installs both BIOS and UEFI GRUB, then boots the installed disk under QEMU BIOS and OVMF UEFI and requires the kernel boot sentinel.

Important limitation: this script runs from a Linux host/live environment. The current NUSANTARA kernel ISO does not yet provide a Linux userspace capable of executing this installer; the script is included in the ISO for extraction/documentation, not as a native in-OS installer.
