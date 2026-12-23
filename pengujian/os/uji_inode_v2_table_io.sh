#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_inode_v2_table_io.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-inode-v2-table-io"
"$BUILD/uji-inode-v2-table-io"
