#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-page-validation.c" \
  "$ROOT/pengujian/os/uji_x86_64_native_user_page_validation_fase708.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE708_NATIVE_USER_PAGE_VALIDATION_OK'
