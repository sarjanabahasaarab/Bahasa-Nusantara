#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_fs_v3_metadata_image_encoders_fase631.c" \
 "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
 "$ROOT/src/runtime/os/components/09-inode-v2.c" \
 "$ROOT/src/runtime/os/components/09-file-metadata.c" \
 "$ROOT/src/runtime/os/components/09-block-device-io.c" \
 "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
 "$ROOT/src/runtime/os/components/09-directory-table.c" \
 -o "$BUILD/uji-metadata-image-encoders"
"$BUILD/uji-metadata-image-encoders"
echo "[LULUS] Inode and directory v2 images encode and round-trip."
