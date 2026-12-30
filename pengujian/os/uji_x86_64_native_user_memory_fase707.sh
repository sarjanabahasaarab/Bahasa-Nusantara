#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-memory.c" \
  "$ROOT/pengujian/os/uji_x86_64_native_user_memory_fase707.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE707_NATIVE_USER_MEMORY_OK'
