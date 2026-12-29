#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/elf64-loader.c" \
  "$ROOT/src/runtime/os/arch/x86_64/elf64-load.c" \
  "$ROOT/pengujian/os/uji_x86_64_elf64_load_fase695.c" -o "$OUT"
"$OUT"
