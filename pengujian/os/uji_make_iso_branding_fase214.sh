#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/bin"
printf 'fake-kernel' > "$TMP/kernel.elf"
printf 'fake-font' > "$TMP/unicode.pf2"
cat > "$TMP/bin/grub-file" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "--is-x86-multiboot2" ]
test -s "$2"
MOCK
cat > "$TMP/bin/xorriso" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "-indev" ]
test -s "$2"
[ "$3" = "-report_el_torito" ]
[ "$4" = "plain" ]
printf 'El Torito boot image: BIOS\nEl Torito boot image: UEFI\n'

MOCK
cat > "$TMP/bin/grub-mkrescue" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
[ "$1" = "-o" ]
OUT="$2"
ISO_DIR="$3"
test -s "$ISO_DIR/boot/kernel.elf"
test -s "$ISO_DIR/boot/grub/fonts/unicode.pf2"
test -s "$ISO_DIR/boot/branding/nusantara-os-icon.jpg"
test -s "$ISO_DIR/boot/branding/nusantara-os-logo.svg"
test -s "$ISO_DIR/boot/branding/nusantara-os-boot.svg"
grep -q 'id="indikator-pemuatan"' "$ISO_DIR/boot/branding/nusantara-os-boot.svg"
grep -q 'repeatCount="indefinite"' "$ISO_DIR/boot/branding/nusantara-os-boot.svg"
grep -q 'BERSATU • MANDIRI • BERDAULAT' "$ISO_DIR/boot/branding/nusantara-os-boot.svg"
test -s "$ISO_DIR/boot/branding/nusantara-os-desktop.svg"
test -s "$ISO_DIR/boot/branding/nusantara-os-login.svg"
test -x "$ISO_DIR/installer/install-bootloader"
test -s "$ISO_DIR/installer/README.md"
bash -n "$ISO_DIR/installer/install-bootloader"
grep -q 'background_image --mode=center /boot/branding/nusantara-os-icon.jpg' "$ISO_DIR/boot/grub/grub.cfg"
grep -q 'terminal_output gfxterm serial' "$ISO_DIR/boot/grub/grub.cfg"
grep -q 'terminal_output console serial' "$ISO_DIR/boot/grub/grub.cfg"
grep -q 'multiboot2 /boot/kernel.elf' "$ISO_DIR/boot/grub/grub.cfg"
printf 'mock-iso' > "$OUT"
MOCK
chmod +x "$TMP/bin/"*
PATH="$TMP/bin:$PATH" GRUB_FONT="$TMP/unicode.pf2" bash "$ROOT/scripts/make-iso" "$TMP/kernel.elf" "$TMP/output.iso"
test "$(cat "$TMP/output.iso")" = "mock-iso"
echo "LULUS: ISO menyertakan identitas NUSANTARA dan konfigurasi splash GRUB."
