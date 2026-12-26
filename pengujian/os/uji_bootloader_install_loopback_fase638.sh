#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
if [[ "$(id -u)" -ne 0 ]]; then
  echo "[GAGAL] Loopback bootloader integration test must run as root." >&2
  exit 1
fi
for tool in sgdisk losetup mkfs.vfat qemu-system-x86_64 grub-install grub-file; do
  command -v "$tool" >/dev/null 2>&1 || { echo "[GAGAL] Tool missing: $tool" >&2; exit 1; }
done
TMP="$(mktemp -d)"
DISK_IMAGE="$TMP/nusantara-test-disk.img"
LOOP=""
BACKUP=""
MOUNT="$TMP/esp"
mkdir -p "$MOUNT"
cleanup() {
  if mountpoint -q "$MOUNT"; then umount "$MOUNT"; fi
  if [[ -n "$LOOP" ]]; then losetup -d "$LOOP" || true; fi
  if [[ -n "$BACKUP" && -d "$BACKUP" ]]; then rm -rf "$BACKUP"; fi
  rm -rf "$TMP"
}
trap cleanup EXIT

bash "$ROOT/scripts/build-kernel" "$TMP/nusantara-kernel.elf"
truncate -s 512M "$DISK_IMAGE"
sgdisk --zap-all "$DISK_IMAGE"
sgdisk -o \
  -n 1:2048:+1M -t 1:EF02 -c 1:BIOS_BOOT \
  -n 2:0:+256M -t 2:EF00 -c 2:EFI_SYSTEM \
  -n 3:0:0 -t 3:8300 -c 3:NUSANTARA_ROOT "$DISK_IMAGE"
LOOP="$(losetup --find --show --partscan "$DISK_IMAGE")"
udevadm settle
BOOT_PART="${LOOP}p2"
ROOT_PART="${LOOP}p3"
test -b "$BOOT_PART" && test -b "$ROOT_PART"
mkfs.vfat -F32 "$BOOT_PART" >/dev/null

DRY="$("$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --mode both --dry-run)"
grep -Fq "[DRY-RUN]" <<<"$DRY"
APPLY="$("$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --mode both \
  --apply --confirm-disk "$LOOP")"
grep -Fq "[SUKSES]" <<<"$APPLY"
BACKUP="$(grep -oE '/var/tmp/nusantara-boot-backup\.[^[:space:]]+' <<<"$APPLY" | tail -n1)"

mount "$BOOT_PART" "$MOUNT"
test -s "$MOUNT/EFI/BOOT/BOOTX64.EFI"
test -s "$MOUNT/boot/grub/i386-pc/core.img"
test -s "$MOUNT/boot/nusantara-kernel.elf"
grub-file --is-x86-multiboot2 "$MOUNT/boot/nusantara-kernel.elf"
umount "$MOUNT"

BIOS_LOG="$TMP/qemu-bios.log"
BIOS_EXIT=0
timeout --signal=TERM --kill-after=2s 20s qemu-system-x86_64 \
  -machine pc -m 512M -drive "file=$DISK_IMAGE,format=raw,if=ide" \
  -serial "file:$BIOS_LOG" -display none -no-reboot -no-shutdown || BIOS_EXIT=$?
[[ "$BIOS_EXIT" -eq 124 || "$BIOS_EXIT" -eq 0 ]]
grep -Fq "NUSANTARA_KERNEL_BOOT_OK" "$BIOS_LOG"

OVMF_CODE=""
OVMF_VARS=""
for candidate in /usr/share/OVMF/OVMF_CODE.fd /usr/share/OVMF/OVMF_CODE_4M.fd /usr/share/edk2/ovmf/OVMF_CODE.fd; do
  if [[ -s "$candidate" && "$candidate" != *secboot* ]]; then OVMF_CODE="$candidate"; break; fi
done
for candidate in /usr/share/OVMF/OVMF_VARS.fd /usr/share/OVMF/OVMF_VARS_4M.fd /usr/share/edk2/ovmf/OVMF_VARS.fd; do
  if [[ -s "$candidate" ]]; then OVMF_VARS="$candidate"; break; fi
done
[[ -n "$OVMF_CODE" && -n "$OVMF_VARS" ]] || { echo "[GAGAL] OVMF firmware files not found." >&2; exit 1; }
cp "$OVMF_VARS" "$TMP/OVMF_VARS.fd"
UEFI_LOG="$TMP/qemu-uefi.log"
UEFI_EXIT=0
timeout --signal=TERM --kill-after=2s 20s qemu-system-x86_64 \
  -machine q35 -m 512M \
  -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE" \
  -drive "if=pflash,format=raw,file=$TMP/OVMF_VARS.fd" \
  -drive "file=$DISK_IMAGE,format=raw,if=ide" \
  -serial "file:$UEFI_LOG" -display none -no-reboot -no-shutdown || UEFI_EXIT=$?
[[ "$UEFI_EXIT" -eq 124 || "$UEFI_EXIT" -eq 0 ]]
grep -Fq "NUSANTARA_KERNEL_BOOT_OK" "$UEFI_LOG"

if [[ -n "$BACKUP" ]]; then rm -rf "$BACKUP"; BACKUP=""; fi
echo "[LULUS] Phase 638 BIOS and UEFI GRUB installation booted the Multiboot2 kernel in QEMU."
