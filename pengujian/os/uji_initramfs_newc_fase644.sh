#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_initramfs_newc_fase644.c" \
 "$ROOT/src/runtime/os/components/09-initramfs-newc.c" \
 -o "$BUILD/uji-initramfs-newc"
"$BUILD/uji-initramfs-newc"
