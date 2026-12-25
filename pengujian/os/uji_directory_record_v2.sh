#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_directory_record_v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  -o "$BUILD/uji-directory-record-v2"
"$BUILD/uji-directory-record-v2"
echo "[LULUS] Loader directory record dengan inode v2 dan output atomik."
