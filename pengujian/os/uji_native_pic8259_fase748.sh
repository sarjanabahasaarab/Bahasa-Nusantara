#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
 "$ROOT/src/runtime/os/arch/x86_64/native-pic8259.c" \
 "$ROOT/pengujian/os/uji_native_pic8259_fase748.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE748_NATIVE_PIC8259_OK'
