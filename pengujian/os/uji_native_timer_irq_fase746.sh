#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
 -I"$ROOT/src/runtime/os/arch/x86_64" \
 "$ROOT/src/runtime/os/arch/x86_64/native-reschedule-gate.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq.c" \
 "$ROOT/pengujian/os/uji_native_timer_irq_fase746.c" -o "$TMP/timer-test"
"$TMP/timer-test"
"${CC:-cc}" -m64 -ffreestanding -fno-stack-protector -c \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq0.S" -o "$TMP/timer-irq.o"
"${NM:-nm}" -g --defined-only "$TMP/timer-irq.o" | grep -Eq '[[:space:]]nus_x86_64_timer_irq0_stub$'
printf '%s\n' 'PHASE746_NATIVE_TIMER_IRQ0_OK'
