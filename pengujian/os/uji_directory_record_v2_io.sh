#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_directory_record_v2_io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2-io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-record.c" \
  "$ROOT/src/runtime/os/components/09-inode-table.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-directory-record-v2-io"
"$BUILD/uji-directory-record-v2-io"
echo "[LULUS] I/O loader direktori v2 menjaga output live saat record rusak."
