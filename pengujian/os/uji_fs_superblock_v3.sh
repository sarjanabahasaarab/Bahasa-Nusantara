#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_superblock_v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock-v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  -o "$BUILD/uji-fs-superblock-v3"
"$BUILD/uji-fs-superblock-v3"
echo "[LULUS] Codec superblock filesystem v3 (CRC dan validasi layout)."
