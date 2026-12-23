#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT"/src/runtime/os/components/*.c \
  "$ROOT/pengujian/os/uji_directory_record_io.c" \
  -o "$BUILD/uji-directory-record-io"
"$BUILD/uji-directory-record-io"
