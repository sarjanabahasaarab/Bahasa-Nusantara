#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
CC="${CC:-cc}"
CLANG="${CLANG:-clang}"
COMMON=(
 "$ROOT/src/runtime/os/arch/x86_64/native-reschedule-gate.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-idt.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-idt.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-pic8259.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-pit8254.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-legacy-timer-platform.c"
 "$ROOT/pengujian/os/uji_native_legacy_timer_platform_fase750.c"
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq0.S"
)
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
 -I"$ROOT/src/runtime/os/arch/x86_64" "${COMMON[@]}" -o "$OUT/platform-test"
"$OUT/platform-test"
for source in native-reschedule-gate native-idt native-timer-idt native-pic8259 native-pit8254 native-timer-irq native-legacy-timer-platform; do
 "$CLANG" --target=x86_64-unknown-none-elf -std=c11 -O2 -ffreestanding -nostdinc \
  -isystem "$("$CLANG" -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu \
  -fno-builtin -Wall -Wextra -Werror -I"$ROOT/src/runtime/os/arch/x86_64" \
  -c "$ROOT/src/runtime/os/arch/x86_64/$source.c" -o "$OUT/$source.o"
done
"$CLANG" --target=x86_64-unknown-none-elf -ffreestanding -fno-pic -c \
 "$ROOT/src/runtime/os/arch/x86_64/native-timer-irq0.S" -o "$OUT/native-timer-irq0.o"
printf '%s\\n' 'PHASE750_NATIVE_LEGACY_TIMER_PLATFORM_OK'
