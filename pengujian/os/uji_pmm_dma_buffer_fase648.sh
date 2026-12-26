#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/memory/physical-frame-allocator.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-sync.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-sync-native.c" \
  "$ROOT/src/runtime/os/arch/x86_64/x86-bootstrap-direct-map.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pmm-dma-buffer.c" \
  "$ROOT/pengujian/os/uji_pmm_dma_buffer_fase648.c" \
  -o "$BUILD/uji-pmm-dma-buffer"
"$BUILD/uji-pmm-dma-buffer"
