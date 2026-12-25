#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_v3_file_read.c" \
  "$ROOT/src/runtime/os/components/09-fs-v3-file-read.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  "$ROOT/src/runtime/os/components/09-inode-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
  "$ROOT/src/runtime/os/components/09-file-data-io.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  -o "$BUILD/uji-fs-v3-file-read"
"$BUILD/uji-fs-v3-file-read"
echo "[LULUS] Read-only file access filesystem v3 memvalidasi inode, extent, bitmap, dan I/O."
