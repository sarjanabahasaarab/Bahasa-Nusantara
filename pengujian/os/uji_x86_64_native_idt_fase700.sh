#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
 "$ROOT/pengujian/os/uji_x86_64_native_idt_fase700.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE700_NATIVE_IDT_OK'
