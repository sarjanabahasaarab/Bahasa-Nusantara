#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-gdt-tss.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-exception-idt.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-fixup.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-exception-dispatcher.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-exception-bridge.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-exception-platform.c" \
  "$ROOT/pengujian/os/uji_native_exception_platform_fase788.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE788_NATIVE_EXCEPTION_PLATFORM_OK'
