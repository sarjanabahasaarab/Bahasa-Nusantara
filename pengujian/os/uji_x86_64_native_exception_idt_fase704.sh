#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-exception-idt.c" \
  "$ROOT/pengujian/os/uji_x86_64_native_exception_idt_fase704.c" \
  -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE704_NATIVE_EXCEPTION_IDT_OK'
