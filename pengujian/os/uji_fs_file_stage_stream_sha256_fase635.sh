#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_fs_file_stage_stream_sha256_fase635.c" \
 "$ROOT/src/runtime/os/components/09-sha256.c" \
 "$ROOT/src/runtime/os/components/09-fs-file-stage-stream.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
 "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
 "$ROOT/src/runtime/os/components/09-block-device-io.c" \
 -o "$BUILD/uji-fs-stream-stage"
"$BUILD/uji-fs-stream-stage"
echo "[LULUS] SHA-256 vectors, streaming file staging, hash and rollback."
