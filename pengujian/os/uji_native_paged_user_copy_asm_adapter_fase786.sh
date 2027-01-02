#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-fixup.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-asm.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-paged-user-copy-asm-adapter.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-asm.S" \
  "$ROOT/pengujian/os/uji_native_paged_user_copy_asm_adapter_fase786.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE786_PAGED_USER_COPY_ASM_ADAPTER_OK'
