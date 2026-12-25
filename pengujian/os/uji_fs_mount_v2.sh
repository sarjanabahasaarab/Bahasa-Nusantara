#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_fs_mount_v2.c" \
  "$ROOT/src/runtime/os/components/09-fs-mount-v2.c" \
  "$ROOT/src/runtime/os/components/09-filesystem-journal.c" \
  "$ROOT/src/runtime/os/components/09-fs-mount.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-fs-layout.c" \
  "$ROOT/src/runtime/os/components/09-superblock-io.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock.c" \
  "$ROOT/src/runtime/os/components/09-bitmap-persistence.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  -o "$BUILD/uji-fs-mount-v2"
"$BUILD/uji-fs-mount-v2"
