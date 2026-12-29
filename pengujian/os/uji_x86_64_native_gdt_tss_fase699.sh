#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/native-gdt-tss.c" \
 "$ROOT/pengujian/os/uji_x86_64_native_gdt_tss_fase699.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE699_NATIVE_GDT_TSS_OK'
