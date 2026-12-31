#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
 -I"$ROOT/src/runtime/os/arch/x86_64" \
 "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-idt.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-pic8259.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-pit8254.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-legacy-timer-platform.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-reschedule-gate.c" \
 "$ROOT/pengujian/os/uji_native_timer_platform_integration_fase752.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE752_NATIVE_TIMER_PLATFORM_INTEGRATION_OK'
