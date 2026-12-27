#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_mount_v3_partuuid.c" \
  "$ROOT/src/runtime/os/components/09-multiboot2-root-device.c" \
  "$ROOT/src/runtime/os/components/09-multiboot2-root-mount.c" \
  "$ROOT/src/runtime/os/components/20-fs-mount-v3-partuuid.c" \
  "$ROOT/src/runtime/os/components/20-gpt-partition-device.c" \
  "$ROOT/src/runtime/os/components/09-fs-mount-v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock-v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  "$ROOT/src/runtime/os/components/09-filesystem-journal-batch.c" \
  "$ROOT/src/runtime/os/components/09-bitmap-persistence.c" \
  "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-partition-block-device.c" \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2-io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  -o "$BUILD/uji-fs-mount-v3-partuuid"
"$BUILD/uji-fs-mount-v3-partuuid"
echo "[LULUS] NUSFS v3 GPT PARTUUID discovery, partition slice and durable mount."
