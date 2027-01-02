#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-timer-idt.c" \
  "$ROOT/pengujian/os/uji_native_timer_idt_fase747.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE747_NATIVE_TIMER_IDT_OK'
