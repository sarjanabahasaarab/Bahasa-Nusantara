#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_fs_file_stage_durable_fase630.c" \
 "$ROOT/src/runtime/os/components/09-fs-file-stage.c" \
 "$ROOT/src/runtime/os/components/09-file-data-io.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
 "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
 "$ROOT/src/runtime/os/components/09-block-device-io.c" \
 -o "$BUILD/uji-fs-file-stage"
"$BUILD/uji-fs-file-stage"
echo "[LULUS] File data + extent map staging, flush ordering and rollback."
