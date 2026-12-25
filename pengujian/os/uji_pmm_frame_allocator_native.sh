#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/03-memory-range.c" \
  "$ROOT/src/runtime/os/components/03-physical-frame-allocator.c" \
  "$ROOT/pengujian/os/uji_pmm_frame_allocator_native.c" \
  -o "$BUILD/uji-pmm-frame-allocator"
"$BUILD/uji-pmm-frame-allocator"
