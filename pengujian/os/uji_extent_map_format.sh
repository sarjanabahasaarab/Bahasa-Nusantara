#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_extent_map_format.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
  -o "$BUILD/uji-extent-map-format"
"$BUILD/uji-extent-map-format"
