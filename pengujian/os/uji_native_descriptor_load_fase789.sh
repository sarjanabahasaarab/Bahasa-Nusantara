#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-descriptor-load.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-descriptor-load.S" \
  "$ROOT/pengujian/os/uji_native_descriptor_load_fase789.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE789_NATIVE_DESCRIPTOR_LOAD_CALLBACKS_OK'
