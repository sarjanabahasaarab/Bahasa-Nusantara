#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  -I"$ROOT/src/runtime/os/memory" \
  "$ROOT/src/runtime/os/arch/x86_64/elf64-space-backend.c" \
  "$ROOT/src/runtime/os/arch/x86_64/x86-page-table.c" \
  "$ROOT/src/runtime/os/arch/x86_64/x86-bootstrap-direct-map.c" \
  "$ROOT/src/runtime/os/memory/physical-frame-allocator.c" \
  "$ROOT/pengujian/os/uji_x86_64_elf64_space_backend_fase696.c" \
  -o "$OUT"
"$OUT"
