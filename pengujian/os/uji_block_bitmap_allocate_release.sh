#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
  "$ROOT/pengujian/os/uji_block_bitmap_allocate_release.c" \
  -o "$BUILD/uji-block-bitmap"
"$BUILD/uji-block-bitmap"
