#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_directory_record.c" \
  "$ROOT/src/runtime/os/components/09-directory-record.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  "$ROOT/src/runtime/os/components/09-inode-table.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  -o "$BUILD/uji-directory-record"
"$BUILD/uji-directory-record"
