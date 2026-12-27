#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_initramfs_module_fase650.c" \
 "$ROOT/src/runtime/os/components/09-initramfs-module.c" \
 "$ROOT/src/runtime/os/components/09-multiboot2-module.c" \
 "$ROOT/src/runtime/os/components/09-initramfs-newc.c" \
 -o "$BUILD/uji-initramfs-module"
"$BUILD/uji-initramfs-module"
