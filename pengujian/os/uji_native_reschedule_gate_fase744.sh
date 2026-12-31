#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-reschedule-gate.c" \
  "$ROOT/pengujian/os/uji_native_reschedule_gate_fase744.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE744_NATIVE_RESCHEDULE_GATE_OK'
