#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_file_data_io.c" \
  "$ROOT/src/runtime/os/components/09-file-data-io.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-file-data-io"
"$BUILD/uji-file-data-io"
