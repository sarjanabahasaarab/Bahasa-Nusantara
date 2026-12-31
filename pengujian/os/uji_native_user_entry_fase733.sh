#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/native-user-entry.c" \
 "$ROOT/pengujian/os/uji_native_user_entry_fase733.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE733_NATIVE_USER_ENTRY_OK'
