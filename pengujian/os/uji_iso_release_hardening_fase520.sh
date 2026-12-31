#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
REPO="$TMP/repo"
mkdir -p "$REPO/scripts" "$REPO/assets/branding" "$REPO/fixture" "$TMP/bin"
cp "$ROOT/scripts/make-iso" "$REPO/scripts/make-iso"
cp "$ROOT/scripts/build-system-seed.ts" "$REPO/scripts/build-system-seed.ts"
cp "$ROOT/scripts/verify-system-initramfs.py" "$REPO/scripts/verify-system-initramfs.py"
mkdir -p "$REPO/src/runtime/os/userland"
cp "$ROOT/src/runtime/os/userland/init.c" "$REPO/src/runtime/os/userland/init.c"
cp "$ROOT/src/runtime/os/userland/init.ld" "$REPO/src/runtime/os/userland/init.ld"
# The copied seed builder uses top-level await; preserve the repository ESM mode.
printf '{"type":"module"}\n' > "$REPO/package.json"
mkdir -p "$REPO/assets/system-seed"
cp -R "$ROOT/assets/system-seed/." "$REPO/assets/system-seed/"
mkdir -p "$REPO/docs/os"
cp "$ROOT/scripts/install-bootloader" "$REPO/scripts/install-bootloader"
cp "$ROOT/docs/os/PHASE-638-BIOS-UEFI-BOOTLOADER-INSTALL.md" "$REPO/docs/os/PHASE-638-BIOS-UEFI-BOOTLOADER-INSTALL.md"
cp "$ROOT/assets/branding/"* "$REPO/assets/branding/"
printf 'fake-kernel' > "$REPO/fixture/kernel.elf"
printf 'fake-font' > "$TMP/unicode.pf2"

cat > "$TMP/bin/grub-file" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "--is-x86-multiboot2" ]
[ -s "$2" ]
[ "${INVALID_KERNEL:-0}" != "1" ]
MOCK

cat > "$TMP/bin/grub-mkrescue" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "-o" ]
OUT="$2"
ISO_DIR="$3"

# ISO staging directory is passed as the third grub-mkrescue argument.
[[ -d "$ISO_DIR" ]]
if [ "${GRUB_MKRESCUE_FAIL:-0}" = "1" ]; then exit 42; fi
test -s "$ISO_DIR/boot/kernel.elf"
test -s "$ISO_DIR/boot/grub/fonts/unicode.pf2"
test -s "$ISO_DIR/boot/branding/nusantara-os-icon.jpg"
grep -q 'multiboot2 /boot/kernel.elf' "$ISO_DIR/boot/grub/grub.cfg"
printf 'mock-iso' > "$OUT"
MOCK

cat > "$TMP/bin/xorriso" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "-indev" ]
test -s "$2"
[ "$3" = "-report_el_torito" ]
[ "$4" = "plain" ]
if [ "${INVALID_ELTORITO:-0}" = "1" ]; then
    printf 'El Torito boot image: BIOS\n'
else
    printf 'El Torito boot image: BIOS\nEl Torito boot image: UEFI\n'
fi

MOCK

chmod +x "$TMP/bin/"*
(
    cd "$TMP"
    PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" EXPECTED_ISO_DIR="$REPO/fixture" \
        bash "$REPO/scripts/make-iso" fixture/kernel.elf fixture/output.iso
)
test "$(cat "$REPO/fixture/output.iso")" = "mock-iso"

# A failed image build must leave the previously published ISO untouched.
if (
    cd "$TMP"
    PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" EXPECTED_ISO_DIR="$REPO/fixture" GRUB_MKRESCUE_FAIL=1 \
        bash "$REPO/scripts/make-iso" fixture/kernel.elf fixture/output.iso
) >/dev/null 2>&1; then
    echo "[GAGAL] Build ISO yang gagal seharusnya ditolak." >&2
    exit 1
fi
test "$(cat "$REPO/fixture/output.iso")" = "mock-iso"

# A boot-catalog validation failure must also preserve the previous ISO.
if (
    cd "$TMP"
    PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" EXPECTED_ISO_DIR="$REPO/fixture" INVALID_ELTORITO=1 \
        bash "$REPO/scripts/make-iso" fixture/kernel.elf fixture/output.iso
) >/dev/null 2>&1; then
    echo "[GAGAL] Katalog El Torito yang tidak lengkap seharusnya ditolak." >&2
    exit 1
fi
test "$(cat "$REPO/fixture/output.iso")" = "mock-iso"

if (
    cd "$TMP"
    PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" EXPECTED_ISO_DIR="$REPO/fixture" INVALID_KERNEL=1 \
        bash "$REPO/scripts/make-iso" fixture/kernel.elf fixture/invalid.iso
) >/dev/null 2>&1; then
    echo "[GAGAL] Kernel non-Multiboot2 seharusnya ditolak." >&2
    exit 1
fi

echo "LULUS: path relatif berbasis root repo, validasi Multiboot2, dan inspeksi El Torito."

# The ISO destination must never overwrite the input kernel, even when the
# destination does not exist yet and both arguments resolve to the same path.
if (
    cd "$TMP"
    PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" EXPECTED_ISO_DIR="$REPO/fixture" \
        bash "$REPO/scripts/make-iso" fixture/kernel.elf fixture/kernel.elf
) >/dev/null 2>&1; then
    echo "[GAGAL] Jalur ISO yang sama dengan kernel masukan harus ditolak." >&2
    exit 1
fi
test "$(cat "$REPO/fixture/kernel.elf")" = "fake-kernel"

echo "LULUS: keluaran ISO tidak dapat menimpa kernel masukan."
