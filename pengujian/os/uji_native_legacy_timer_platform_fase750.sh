#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
CLANG="${CLANG:-clang}"
"$CLANG" --target=x86_64-unknown-none-elf -std=c11 -O2 -ffreestanding -nostdinc \
 -isystem "$("$CLANG" -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu \
 -fno-builtin -Wall -Wextra -Werror -c \
 "$ROOT/src/runtime/os/arch/x86_64/native-legacy-timer-platform.c" -o "$OUT/platform.o"
"$CLANG" --target=x86_64-unknown-none-elf -ffreestanding -fno-pic -c \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq0.S" -o "$OUT/irq0.o"
printf '%s\n' 'PHASE750_NATIVE_LEGACY_TIMER_PLATFORM_COMPILE_OK'
