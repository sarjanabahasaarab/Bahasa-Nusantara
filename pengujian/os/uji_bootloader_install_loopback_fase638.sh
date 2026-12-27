#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
if [[ "$(id -u)" -ne 0 ]]; then
  echo "[GAGAL] Loopback bootloader integration test must run as root." >&2
  exit 1
fi
for tool in sgdisk losetup mkfs.vfat qemu-system-x86_64 grub-install grub-file sha256sum; do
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
(cd "$ROOT" && npx tsx scripts/build-system-seed.ts "$TMP/nusantara-system-seed.cpio")
test -s "$TMP/nusantara-system-seed.cpio"
truncate -s 512M "$DISK_IMAGE"
modprobe loop || { echo "[GAGAL] Kernel loop module cannot be loaded." >&2; exit 1; }
[[ -e /dev/loop-control ]] || { echo "[GAGAL] /dev/loop-control is unavailable in this runner." >&2; exit 1; }
sgdisk --zap-all "$DISK_IMAGE"
sgdisk -o \
  -n 1:2048:+1M -t 1:EF02 -c 1:BIOS_BOOT \
  -n 2:0:+256M -t 2:EF00 -c 2:EFI_SYSTEM \
  -n 3:0:0 -t 3:8300 -c 3:NUSANTARA_ROOT "$DISK_IMAGE"
LOOP="$(losetup --find --show --partscan "$DISK_IMAGE")" || { echo "[GAGAL] Could not attach loopback disk." >&2; exit 1; }
if command -v partx >/dev/null 2>&1; then partx -u "$LOOP" || true; fi
if command -v udevadm >/dev/null 2>&1; then udevadm settle || true; fi
BOOT_PART="${LOOP}p2"
ROOT_PART="${LOOP}p3"
ROOT_PARTUUID="$(blkid -o value -s PARTUUID "$ROOT_PART")"
for attempt in $(seq 1 50); do
  [[ -b "$BOOT_PART" && -b "$ROOT_PART" ]] && break
  sleep 0.1
done
[[ -b "$BOOT_PART" && -b "$ROOT_PART" ]] || { echo "[GAGAL] Loop partition devices did not appear: $BOOT_PART / $ROOT_PART" >&2; losetup -l; ls -l /dev/loop* 2>/dev/null || true; exit 1; }
mkfs.vfat -F32 "$BOOT_PART" >/dev/null || { echo "[GAGAL] Could not format test ESP: $BOOT_PART" >&2; exit 1; }

# Inject a partial BIOS install failure and require byte-for-byte disk rollback.
BEFORE_HASH="$(sha256sum "$DISK_IMAGE" | awk '{print $1}')"
mkdir -p "$TMP/mockbin"
cat > "$TMP/mockbin/grub-install" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
if [[ "${1:-}" == "--version" ]]; then echo "grub-install mock"; exit 0; fi
BOOT_DIR=""
for arg in "$@"; do
  case "$arg" in --boot-directory=*) BOOT_DIR="${arg#*=}" ;; esac
done
mkdir -p "$BOOT_DIR/grub"
printf 'partial-write' > "$BOOT_DIR/grub/mock-damage"
dd if=/dev/zero of="$MOCK_BIOS_PART" bs=512 count=1 conv=notrunc status=none
exit 42
MOCK
chmod +x "$TMP/mockbin/grub-install"
set +e
FAIL_OUTPUT="$(PATH="$TMP/mockbin:$PATH" MOCK_BIOS_PART="${LOOP}p1" \
  bash "$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --seed "$TMP/nusantara-system-seed.cpio" \
  --mode both --apply --confirm-disk "$LOOP" 2>&1)"
FAIL_STATUS=$?
set -e
[[ "$FAIL_STATUS" -ne 0 ]]
if ! grep -Fq "[PULIH]" <<<"$FAIL_OUTPUT"; then
  printf '[GAGAL] Injected installer failure did not reach rollback path (status %s):\n%s\n' "$FAIL_STATUS" "$FAIL_OUTPUT" >&2
  exit 1
fi
FAIL_BACKUP="$(grep -oE '/var/tmp/nusantara-boot-backup\.[^[:space:]]+' <<<"$FAIL_OUTPUT" | tail -n1)"
[[ -n "$FAIL_BACKUP" ]]
rm -rf "$FAIL_BACKUP"
AFTER_HASH="$(sha256sum "$DISK_IMAGE" | awk '{print $1}')"
[[ "$BEFORE_HASH" == "$AFTER_HASH" ]]

# If the first unmount fails, rollback must not write raw images over a
# still-mounted ESP. The cleanup retry succeeds, and this test restores its
# disposable image from a byte-for-byte copy before continuing.
cp "$DISK_IMAGE" "$TMP/disk-before-unmount-failure.img"
cat > "$TMP/mockbin/umount" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
if [[ ! -e "$MOCK_UMOUNT_COUNT_FILE" ]]; then
  : > "$MOCK_UMOUNT_COUNT_FILE"
  exit 32
fi
exec /usr/bin/umount "$@"
MOCK
chmod +x "$TMP/mockbin/umount"
set +e
UNMOUNT_OUTPUT="$(PATH="$TMP/mockbin:$PATH" MOCK_BIOS_PART="${LOOP}p1" \
  MOCK_UMOUNT_COUNT_FILE="$TMP/umount-count" \
  bash "$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --seed "$TMP/nusantara-system-seed.cpio" \
  --mode both --apply --confirm-disk "$LOOP" 2>&1)"
UNMOUNT_STATUS=$?
set -e
[[ "$UNMOUNT_STATUS" -ne 0 ]]
grep -Fq "[KRITIS] ESP masih ter-mount" <<<"$UNMOUNT_OUTPUT"
if grep -Fq "[PULIH]" <<<"$UNMOUNT_OUTPUT"; then
  echo "[GAGAL] Installer mengklaim pemulihan berhasil walau unmount gagal." >&2
  exit 1
fi
UNMOUNT_BACKUP="$(grep -oE '/var/tmp/nusantara-boot-backup\.[^[:space:]]+' <<<"$UNMOUNT_OUTPUT" | tail -n1)"
[[ -n "$UNMOUNT_BACKUP" && -d "$UNMOUNT_BACKUP" ]]
rm -rf "$UNMOUNT_BACKUP"
dd if="$TMP/disk-before-unmount-failure.img" of="$DISK_IMAGE" bs=4M conv=fsync status=none

DRY="$(bash "$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --seed "$TMP/nusantara-system-seed.cpio" --mode both --dry-run)"
grep -Fq "[DRY-RUN]" <<<"$DRY"
APPLY="$(bash "$ROOT/scripts/install-bootloader" --disk "$LOOP" --boot-partition "$BOOT_PART" \
  --root-partition "$ROOT_PART" --kernel "$TMP/nusantara-kernel.elf" --seed "$TMP/nusantara-system-seed.cpio" --mode both \
  --apply --confirm-disk "$LOOP")"
grep -Fq "[SUKSES]" <<<"$APPLY"
BACKUP="$(grep -oE '/var/tmp/nusantara-boot-backup\.[^[:space:]]+' <<<"$APPLY" | tail -n1)"

mount "$BOOT_PART" "$MOUNT"
test -s "$MOUNT/EFI/BOOT/BOOTX64.EFI"
test -s "$MOUNT/boot/grub/i386-pc/core.img"
test -s "$MOUNT/boot/nusantara-kernel.elf"
test -s "$MOUNT/boot/nusantara-system-seed.cpio"
[[ "$(head -c 6 "$MOUNT/boot/nusantara-system-seed.cpio")" == "070701" ]]
grub-file --is-x86-multiboot2 "$MOUNT/boot/nusantara-kernel.elf"
umount "$MOUNT"

BIOS_LOG="$TMP/qemu-bios.log"
BIOS_EXIT=0
timeout --signal=TERM --kill-after=2s 20s qemu-system-x86_64 \
  -machine pc -m 512M -drive "file=$DISK_IMAGE,format=raw,if=ide" \
  -serial "file:$BIOS_LOG" -display none -no-reboot -no-shutdown || BIOS_EXIT=$?
[[ "$BIOS_EXIT" -eq 124 || "$BIOS_EXIT" -eq 0 ]]
if ! grep -Fq "NUSANTARA_ROOT_PARTUUID_OK $ROOT_PARTUUID" "$BIOS_LOG"; then
  echo "[GAGAL] BIOS QEMU tidak melaporkan root PARTUUID yang diharapkan. Serial log:"
  cat "$BIOS_LOG" || true
  exit 1
fi
if ! grep -Fq "NUSANTARA_KERNEL_BOOT_OK" "$BIOS_LOG"; then
  echo "[GAGAL] BIOS QEMU tidak mencapai kernel boot sentinel. Serial log:"
  cat "$BIOS_LOG" || true
  exit 1
fi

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
if ! grep -Fq "NUSANTARA_ROOT_PARTUUID_OK $ROOT_PARTUUID" "$UEFI_LOG"; then
  echo "[GAGAL] UEFI QEMU tidak melaporkan root PARTUUID yang diharapkan. Serial log:"
  cat "$UEFI_LOG" || true
  exit 1
fi
if ! grep -Fq "NUSANTARA_KERNEL_BOOT_OK" "$UEFI_LOG"; then
  echo "[GAGAL] UEFI QEMU tidak mencapai kernel boot sentinel. Serial log:"
  cat "$UEFI_LOG" || true
  exit 1
fi

if [[ -n "$BACKUP" ]]; then rm -rf "$BACKUP"; BACKUP=""; fi
echo "[LULUS] Phase 638 BIOS and UEFI GRUB installation booted the Multiboot2 kernel in QEMU."
