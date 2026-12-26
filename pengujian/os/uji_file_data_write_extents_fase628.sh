#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_file_data_write_extents_fase628.c" \
 "$ROOT/src/runtime/os/components/09-file-data-io.c" \
 "$ROOT/src/runtime/os/components/09-block-device-io.c" \
 -o "$BUILD/uji-file-data-write"
"$BUILD/uji-file-data-write"
echo "[LULUS] File data writes stay within validated data extents."
