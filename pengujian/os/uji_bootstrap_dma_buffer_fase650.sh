#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/x86-bootstrap-direct-map.c" \
  "$ROOT/src/runtime/os/arch/x86_64/bootstrap-dma-buffer.c" \
  "$ROOT/pengujian/os/uji_bootstrap_dma_buffer_fase650.c" \
  -o "$BUILD/uji-bootstrap-dma-buffer"
"$BUILD/uji-bootstrap-dma-buffer"
